#ifdef WLED_ZB_OTA
#include "wled_zb_ota.h"
#include <esp_ota_ops.h>
#include <esp_timer.h>
#include <mbedtls/ecdsa.h>
#include <mbedtls/sha256.h>
#include <atomic>

#if !CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE
#error "Zigbee A/B builds require rollback support"
#endif

// The patched dispatcher exports this symbol only when it routes OTA through
// the signed handler. Don't silently fall back to the unsigned Arduino client.
extern "C" void wledZbOtaHandlerInstalled();
extern "C" bool verifyRollbackLater() { return true; }

namespace {
constexpr size_t manifestSize = 48;
constexpr size_t prefixSize = 6 + manifestSize + 64;
const esp_partition_t *target = nullptr;
uint8_t publicKey[65] = {};
std::atomic<bool> ready{false};
bool pending = false;
esp_timer_handle_t deadline = nullptr;

struct Transfer {
  bool receiving = false;
  bool writing = false;
  bool checked = false;
  esp_ota_handle_t handle = 0;
  uint8_t prefix[prefixSize] = {};
  size_t used = 0;
  uint32_t version = 0;
  uint32_t remaining = 0;
};
Transfer rx;

uint16_t le16(const uint8_t *p) { return p[0] | (uint16_t(p[1]) << 8); }
uint32_t le32(const uint8_t *p) { return le16(p) | (uint32_t(le16(p+2)) << 16); }

bool verifySignature(const uint8_t *m) {
  uint8_t digest[32];
  mbedtls_ecp_group group;
  mbedtls_ecp_point point;
  mbedtls_mpi r, s;
  mbedtls_ecp_group_init(&group);
  mbedtls_ecp_point_init(&point);
  mbedtls_mpi_init(&r);
  mbedtls_mpi_init(&s);
  const bool valid =
    mbedtls_sha256(m, manifestSize, digest, 0) == 0 &&
    mbedtls_ecp_group_load(&group, MBEDTLS_ECP_DP_SECP256R1) == 0 &&
    mbedtls_ecp_point_read_binary(&group, &point, publicKey, sizeof(publicKey)) == 0 &&
    mbedtls_ecp_check_pubkey(&group, &point) == 0 &&
    mbedtls_mpi_read_binary(&r, m + manifestSize, 32) == 0 &&
    mbedtls_mpi_read_binary(&s, m + manifestSize + 32, 32) == 0 &&
    mbedtls_ecdsa_verify(&group, digest, sizeof(digest), &point, &r, &s) == 0;
  mbedtls_mpi_free(&s);
  mbedtls_mpi_free(&r);
  mbedtls_ecp_point_free(&point);
  mbedtls_ecp_group_free(&group);
  return valid;
}

void clearTransfer() {
  if (rx.writing) esp_ota_abort(rx.handle);
  rx = Transfer{};
}

esp_err_t reject(const char *why) {
  clearTransfer();
  Serial.printf("WLED_OTA: rejected %s\n", why);
  return ESP_FAIL;
}

bool beginImage(const esp_zb_ota_file_header_t &h) {
  const uint8_t *m = rx.prefix + 6;
  const uint32_t size = le32(m+12);
  const uint32_t version = le32(m+8);
  if (!target || size < 256 || size > target->size ||
      le16(rx.prefix) != 0 || le32(rx.prefix+2) != size + prefixSize - 6 ||
      memcmp(m, "WZB1", 4) || le16(m+4) != OTA_VENDOR || le16(m+6) != OTA_IMAGE ||
      h.manufacturer_code != OTA_VENDOR || h.image_type != OTA_IMAGE ||
      version != h.file_version || version <= OTA_VERSION ||
      !verifySignature(m)) return false;
  // No erase until target, bounds, version and signature pass.
  if (esp_ota_begin(target, OTA_WITH_SEQUENTIAL_WRITES, &rx.handle) != ESP_OK) return false;
  rx.writing = true;
  rx.version = version;
  rx.remaining = size;
  Serial.printf("WLED_OTA: signed version %lu -> %s (%lu bytes)\n",
                (unsigned long)version, target->label, (unsigned long)size);
  return true;
}

esp_err_t receive(const esp_zb_zcl_ota_upgrade_value_message_t &msg) {
  if (!rx.receiving || (msg.payload_size && !msg.payload)) return reject("state");
  const uint8_t *p = msg.payload;
  size_t n = msg.payload_size;
  if (!n) return ESP_OK;
  if (rx.used < prefixSize) {
    size_t take = prefixSize - rx.used;
    if (take > n) take = n;
    memcpy(rx.prefix + rx.used, p, take);
    rx.used += take;
    p += take;
    n -= take;
    if (rx.used < prefixSize) return ESP_OK;
    if (!beginImage(msg.ota_header)) return reject("manifest or slot");
  }
  if (n > rx.remaining || (n && esp_ota_write(rx.handle, p, n) != ESP_OK)) return reject("block");
  rx.remaining -= n;
  return ESP_OK;
}

void restartUnconfirmed(void *) { esp_restart(); }
} // namespace

extern "C" esp_err_t wledZbOtaEvent(esp_zb_core_action_callback_id_t id, const void *raw) {
  if (!raw || !ready.load()) return ESP_FAIL;
  if (id == ESP_ZB_CORE_OTA_UPGRADE_QUERY_IMAGE_RESP_CB_ID) {
    const auto &q = *static_cast<const esp_zb_zcl_ota_upgrade_query_image_resp_message_t *>(raw);
    if (q.info.status != ESP_ZB_ZCL_STATUS_SUCCESS || q.query_status != 0) return ESP_OK;
    return q.manufacturer_code == OTA_VENDOR && q.image_type == OTA_IMAGE &&
           q.file_version > OTA_VERSION && q.image_size > prefixSize &&
           q.image_size <= OTA_SLOT_SIZE + prefixSize + 56 ? ESP_OK : ESP_FAIL;
  }
  const auto &msg = *static_cast<const esp_zb_zcl_ota_upgrade_value_message_t *>(raw);
  if (msg.info.status != ESP_ZB_ZCL_STATUS_SUCCESS) return reject("transport");
  switch (msg.upgrade_status) {
    case ESP_ZB_ZCL_OTA_UPGRADE_STATUS_START:
      clearTransfer();
      rx.receiving = true;
      return ESP_OK;
    case ESP_ZB_ZCL_OTA_UPGRADE_STATUS_RECEIVE:
      return receive(msg);
    case ESP_ZB_ZCL_OTA_UPGRADE_STATUS_CHECK: {
      if (!rx.receiving || !rx.writing || rx.remaining) return reject("incomplete");
      rx.receiving = rx.writing = false;
      uint8_t digest[32];
      if (esp_ota_end(rx.handle) != ESP_OK ||
          esp_partition_get_sha256(target, digest) != ESP_OK ||
          memcmp(digest, rx.prefix + 6 + 16, sizeof(digest))) return reject("digest");
      rx.checked = true;
      return ESP_OK;
    }
    case ESP_ZB_ZCL_OTA_UPGRADE_STATUS_FINISH:
      if (!rx.checked || esp_ota_set_boot_partition(target) != ESP_OK) return reject("activation");
      Serial.println("WLED_OTA: verified, rebooting");
      esp_restart();
      return ESP_OK;
    case ESP_ZB_ZCL_OTA_UPGRADE_STATUS_ABORT:
    case ESP_ZB_ZCL_OTA_UPGRADE_STATUS_ERROR:
    case ESP_ZB_ZCL_OTA_UPGRADE_STATUS_SERVER_NOT_FOUND:
      clearTransfer();
      return ESP_OK;
    default: return ESP_OK;
  }
}

void wledOtaBoot() {
  const auto *running = esp_ota_get_running_partition();
  esp_ota_img_states_t state;
  pending = running && esp_ota_get_state_partition(running, &state) == ESP_OK &&
            state == ESP_OTA_IMG_PENDING_VERIFY;
  Serial.printf("WLED-C6-AB1:0.8.0-a" WLED_OTA_STR(WLED_OTA_BUILD) " slot=%s pending=%u\n",
                running ? running->label : "?", unsigned(pending));
  if (pending) {
    esp_timer_create_args_t args = {};
    args.callback = restartUnconfirmed;
    args.name = "ota_guard";
    if (esp_timer_create(&args, &deadline) != ESP_OK ||
        esp_timer_start_once(deadline, 180000000ULL) != ESP_OK) esp_restart();
  }
}

bool wledOtaRegister(ZigbeeEP &ep) {
  wledZbOtaHandlerInstalled();
  const auto *running = esp_ota_get_running_partition();
  target = esp_ota_get_next_update_partition(nullptr);
  const auto *key = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, "ota_key");
  if (!running || !target || target->address == running->address ||
      running->size != OTA_SLOT_SIZE || target->size != OTA_SLOT_SIZE ||
      !key || key->address != 0x3ea000 || esp_partition_read(key, 0, publicKey, sizeof(publicKey)) != ESP_OK ||
      publicKey[0] != 4 || !ep.addOTAClient(OTA_VERSION, 0xffffffffu, 1, OTA_VENDOR, OTA_IMAGE, 50)) {
    Serial.println("WLED_OTA: disabled (check partition layout and public key)");
    return false;
  }
  ready.store(true);
  Serial.println("WLED_OTA: client enabled");
  return true;
}

void wledOtaTick() {
  static uint32_t joinedAt = 0;
  if (!pending || !ready.load()) return;
  if (!Zigbee.connected()) { joinedAt = 0; return; }
  const uint32_t now = millis();
  if (!joinedAt) joinedAt = now;
  if (now - joinedAt < 20000) return;
  if (esp_ota_mark_app_valid_cancel_rollback() != ESP_OK) esp_restart();
  pending = false;
  esp_timer_stop(deadline);
  esp_timer_delete(deadline);
  Serial.println("WLED_OTA: confirmed after join");
}
#endif
