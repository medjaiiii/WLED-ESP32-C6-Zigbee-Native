#pragma once

#ifdef WLED_ZB_OTA
#include "wled_zb_ota.h"
#else
static constexpr char WLED_ZB_VERSION[] = "0.7.0-beta";
#endif
static constexpr uint16_t WLED_FX_CLUSTER = 0xFCB0;

static uint8_t fxValues[4] = {0, 0, 128, 128};
static uint16_t fxInitial[24];
static QueueHandle_t fxQueues[24] = {};

static bool fxDirty = false;
static uint32_t fxChangedAt = 0;

static bool fxValid(unsigned id, unsigned value)
{
  if (value > 255) return false;

  if (id == 0) {
    return value < strip.getModeCount() &&
      strncmp_P("RSVD", strip.getModeData(value), 4) != 0;
  }

  if (id == 1) {
    return value < FIXED_PALETTE_COUNT ||
      value >= 256U - customPalettes.size();
  }

  return id < 4;
}

#include "wled_zb_power.h"
#include "wled_zb_hardware.h"
#include "wled_zb_extra.h"
#include "wled_zb_relay.h"
#include "wled_zb_diag.h"

static void fxInit()
{
  powerInit();
  hwInit();
  Preferences p;

  if (p.begin("wledzb", true)) {
    if (p.getBytesLength("fx") == sizeof(fxValues)) {
      p.getBytes("fx", fxValues, sizeof(fxValues));
    }
    p.end();
  }

  for (unsigned i = 0; i < 4; i++) {
    if (!fxValid(i, fxValues[i])) fxValues[i] = 0;

    fxInitial[i] = fxValues[i];
    fxQueues[i] = xQueueCreate(1, sizeof(uint16_t));
  }

  Serial.printf(
    "WLED_FX: Restored FX=%u PAL=%u SX=%u IX=%u\n",
    fxValues[0], fxValues[1],
    fxValues[2], fxValues[3]
  );
}

class WledZigbeeLight : public ZigbeeColorDimmableLight {
public:
  explicit WledZigbeeLight(uint8_t ep)
    : ZigbeeColorDimmableLight(ep) {}

  bool addFirmwareVersion()
  {
    // ZCL SWBuildID is a length-prefixed string of up to 16 characters.
    constexpr size_t length = sizeof(WLED_ZB_VERSION) - 1;
    static_assert(length <= 16, "SWBuildID too long");
    static uint8_t version[1 + length];
    version[0] = length;
    memcpy(version + 1, WLED_ZB_VERSION, length);

    auto *basic = esp_zb_cluster_list_get_cluster(
      _cluster_list,
      ESP_ZB_ZCL_CLUSTER_ID_BASIC,
      ESP_ZB_ZCL_CLUSTER_SERVER_ROLE
    );

    if (!basic) return false;

    return esp_zb_basic_cluster_add_attr(
      basic,
      ESP_ZB_ZCL_ATTR_BASIC_SW_BUILD_ID,
      version
    ) == ESP_OK;
  }

  bool addFxCluster()
  {
    auto *attrs = esp_zb_zcl_attr_list_create(WLED_FX_CLUSTER);
    if (!attrs) return false;

    for (uint16_t i = 0; i < 16; i++) {
      if (esp_zb_custom_cluster_add_custom_attr(
          attrs, i,
          ESP_ZB_ZCL_ATTR_TYPE_U16,
          ESP_ZB_ZCL_ATTR_ACCESS_READ_WRITE,
          &fxInitial[i]) != ESP_OK) {
        return false;
      }
    }

    for (uint16_t i = 0; i < 3; i++) {
      if (esp_zb_custom_cluster_add_custom_attr(
          attrs, 16 + i,
          ESP_ZB_ZCL_ATTR_TYPE_U32,
          ESP_ZB_ZCL_ATTR_ACCESS_READ_WRITE,
          &rgbInitial[i]) != ESP_OK) {
        return false;
      }
    }

    for (uint16_t i = 19; i < 24; i++) {
      if (esp_zb_custom_cluster_add_custom_attr(
          attrs, i,
          ESP_ZB_ZCL_ATTR_TYPE_U16,
          ESP_ZB_ZCL_ATTR_ACCESS_READ_WRITE,
          &fxInitial[i]) != ESP_OK) {
        return false;
      }
    }

    if (!diagAddAttributes(attrs)) return false;

    return esp_zb_cluster_list_add_custom_cluster(
      _cluster_list,
      attrs,
      ESP_ZB_ZCL_CLUSTER_SERVER_ROLE
    ) == ESP_OK;
  }

protected:
  void zbAttributeSet(
    const esp_zb_zcl_set_attr_value_message_t *msg
  ) override
  {
    if (!msg) return;

    if (msg->info.cluster != WLED_FX_CLUSTER) {
      ZigbeeColorDimmableLight::zbAttributeSet(msg);
      return;
    }

    unsigned id = msg->attribute.id;

    Serial.printf(
      "FX_RX: Cluster=0x%04X Attr=%u Type=%u Size=%u\n",
      msg->info.cluster,
      id,
      msg->attribute.data.type,
      msg->attribute.data.size
    );

    if (id >= 16 && id < 19) {
      unsigned index = id - 16;

      if (msg->attribute.data.type == ESP_ZB_ZCL_ATTR_TYPE_U32 &&
          msg->attribute.data.size == sizeof(uint32_t) &&
          msg->attribute.data.value &&
          rgbQueues[index]) {

        uint32_t value;
        memcpy(&value, msg->attribute.data.value, sizeof(value));

        xQueueOverwrite(rgbQueues[index], &value);
      }

      return;
    }

    if (id >= 24 ||
        msg->attribute.data.type != ESP_ZB_ZCL_ATTR_TYPE_U16 ||
        msg->attribute.data.size != sizeof(uint16_t) ||
        !msg->attribute.data.value ||
        !fxQueues[id]) {
      return;
    }

    uint16_t value;

    memcpy(&value, msg->attribute.data.value, sizeof(value));

    xQueueOverwrite(fxQueues[id], &value);
  }
};

static void fxApply()
{
  Segment &seg = strip.getMainSegment();

  seg.setMode(fxValues[0], false);
  seg.setPalette(fxValues[1]);

  seg.speed = fxValues[2];
  seg.intensity = fxValues[3];

  stateChanged = true;
  stateUpdated(CALL_MODE_NO_NOTIFY);
  strip.trigger();

  Serial.printf(
    "WLED_FX: FX=%u PAL=%u SX=%u IX=%u\n",
    seg.mode, seg.palette, seg.speed, seg.intensity
  );
}

#if defined(WLED_ZB_DUMP_CATALOG) && WLED_ZB_DUMP_CATALOG
static void fxDumpCatalog()
{
  DynamicJsonDocument doc(16384);
  JsonArray names = doc.to<JsonArray>();

  for (unsigned i = 0; i < strip.getModeCount(); i++) {
    char name[256];

    strncpy_P(name, strip.getModeData(i), sizeof(name)-1);
    name[sizeof(name)-1] = 0;

    char *end = strchr(name, '@');
    if (end) *end = 0;

    names.add(name);
  }

  if (!doc.overflowed()) {
    Serial.print("const fxNames = ");
    serializeJson(names, Serial);
    Serial.println(";");
  }

  Serial.print("const paletteNames = ");
  Serial.print(FPSTR(JSON_palette_names));
  Serial.println(";");

  Serial.printf(
    "const customPaletteCount = %u;\n",
    (unsigned)customPalettes.size()
  );
}
#endif

static void fxTick()
{
  static bool first = true;
  bool changed = first;
  first = false;

  for (unsigned i = 0; i < 4; i++) {
    uint16_t value;

    if (!fxQueues[i] ||
        xQueueReceive(fxQueues[i], &value, 0) != pdTRUE) {
      continue;
    }

    if (!fxValid(i, value)) {
      Serial.printf(
        "WLED_FX: Invalid attribute %u value %u\n", i, value
      );

      if (esp_zb_lock_acquire(pdMS_TO_TICKS(20))) {
        uint16_t actual = fxValues[i];

        esp_zb_zcl_set_attribute_val(
          10, WLED_FX_CLUSTER,
          ESP_ZB_ZCL_CLUSTER_SERVER_ROLE,
          i, &actual, false
        );

        esp_zb_lock_release();
      }

      continue;
    }

    if (fxValues[i] != value) {
      fxValues[i] = value;
      changed = true;
      fxDirty = true;
      fxChangedAt = millis();
    }
  }

  if (changed) fxApply();

  if (fxDirty && millis() - fxChangedAt >= 5000) {
    Preferences p;

    if (p.begin("wledzb", false)) {
      size_t written = p.putBytes(
        "fx", fxValues, sizeof(fxValues)
      );

      p.end();

      if (written == sizeof(fxValues)) {
        fxDirty = false;
        Serial.println("WLED_FX: Settings saved");
      }
    }

    fxChangedAt = millis();
  }

#if defined(WLED_ZB_DUMP_CATALOG) && WLED_ZB_DUMP_CATALOG
  static bool dump1 = false;
  static bool dump2 = false;
  if (!dump1 && millis() >= 15000) {
    dump1 = true;
    fxDumpCatalog();
  }

  if (!dump2 && millis() >= 60000) {
    dump2 = true;
    fxDumpCatalog();
  }
#endif
}
