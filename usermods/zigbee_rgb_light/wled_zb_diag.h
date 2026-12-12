#pragma once

#include <esp_system.h>
#include <esp_timer.h>

// Cluster 0xFCB0: IDs 0-23 are the existing v0.6 controls.
// IDs 24-29 are read-only uint32 diagnostics, sampled locally.
static constexpr uint16_t WLED_DIAG_FIRST = 24;
static constexpr uint16_t WLED_DIAG_COUNT = 6;
static uint32_t diagInitial[WLED_DIAG_COUNT] = {};

static bool diagAddAttributes(esp_zb_attribute_list_t *attrs)
{
  diagInitial[0] = static_cast<uint32_t>(esp_timer_get_time() / 1000000LL);
  diagInitial[1] = ESP.getFreeHeap();
  diagInitial[2] = ESP.getMinFreeHeap();
  diagInitial[3] = static_cast<uint32_t>(esp_reset_reason());
  diagInitial[4] = 0; // Not joined yet; channel unknown.
  diagInitial[5] = ESP.getFlashChipSize();

  for (uint16_t i = 0; i < WLED_DIAG_COUNT; ++i) {
    if (esp_zb_custom_cluster_add_custom_attr(
          attrs, WLED_DIAG_FIRST + i,
          ESP_ZB_ZCL_ATTR_TYPE_U32,
          ESP_ZB_ZCL_ATTR_ACCESS_READ_ONLY,
          &diagInitial[i]) != ESP_OK) {
      return false;
    }
  }
  return true;
}

static void diagTick()
{
  static bool sampled = false;
  static uint32_t lastSample = 0;
  if (!Zigbee.connected()) {
    sampled = false;
    return;
  }
  const uint32_t now = millis();
  if (sampled && now - lastSample < 10000U) return;
  lastSample = now;
  sampled = true;

  // Update the local ZCL values; no unsolicited network reports.
  // Read requests from the converter return the latest sample.
  if (!esp_zb_lock_acquire(pdMS_TO_TICKS(20))) return;
  const uint32_t channel = esp_zb_get_current_channel();
  uint32_t values[WLED_DIAG_COUNT] = {
    static_cast<uint32_t>(esp_timer_get_time() / 1000000LL),
    ESP.getFreeHeap(),
    ESP.getMinFreeHeap(),
    static_cast<uint32_t>(esp_reset_reason()),
    (channel >= 11 && channel <= 26) ? channel : 0U,
    ESP.getFlashChipSize()
  };

  for (uint16_t i = 0; i < WLED_DIAG_COUNT; ++i) {
    esp_zb_zcl_set_attribute_val(
      10, WLED_FX_CLUSTER,
      ESP_ZB_ZCL_CLUSTER_SERVER_ROLE,
      WLED_DIAG_FIRST + i, &values[i], false
    );
  }
  esp_zb_lock_release();
}
