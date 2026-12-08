#pragma once

#include "../../wled00/zb_hw_config.h"

static ZbHwConfig hwActive = {20, 2, COL_ORDER_RGB, TYPE_WS2812_RGB};
static ZbHwConfig hwPending = hwActive;

static uint16_t bootPolicy = 2;

static bool hwApplyPending = false;
static uint32_t hwApplyStarted = 0;

static bool hwRestartPending = false;
static uint32_t hwRestartTime = 0;

static void hwInit()
{
  Bus *bus = BusManager::getBus(0);

  if (bus && bus->isOk()) {
    uint8_t pins[OUTPUT_MAX_PINS] = {};

    bus->getPins(pins);

    ZbHwConfig actual = {
      bus->getLength(),
      pins[0],
      bus->getColorOrder(),
      bus->getType()
    };

    if (zbHwValid(actual)) hwActive = actual;
  }

  hwPending = hwActive;

  fxInitial[8]  = hwActive.pixels;
  fxInitial[9]  = hwActive.pin;
  fxInitial[10] = hwActive.order;
  fxInitial[11] = hwActive.type;
  fxInitial[12] = 0;

  Preferences bootPrefs;

  if (bootPrefs.begin("wledzb", true)) {
    bootPolicy = bootPrefs.getUShort("bootPolicy", 2);
    bootPrefs.end();
  }

  if (bootPolicy > 2) bootPolicy = 2;

  fxInitial[13] = bootPolicy;

  Serial.printf(
    "WLED_BOOT: Policy=%u\n", bootPolicy
  );

  for (unsigned i = 8; i < 14; i++) {
    fxQueues[i] = xQueueCreate(1, sizeof(uint16_t));
  }

  Serial.printf(
    "WLED_HW: Active pixels=%u pin=%u order=%u type=%u\n",
    hwActive.pixels, hwActive.pin,
    hwActive.order, hwActive.type
  );
}

static void hwSyncAttribute(uint16_t id, uint16_t value)
{
  if (esp_zb_lock_acquire(pdMS_TO_TICKS(20))) {
    esp_zb_zcl_set_attribute_val(
      10, WLED_FX_CLUSTER,
      ESP_ZB_ZCL_CLUSTER_SERVER_ROLE,
      id, &value, false
    );

    esp_zb_lock_release();
  }
}

static void hwTick(bool settingsSaved)
{
  if (hwRestartPending) {
    if (millis() - hwRestartTime >= 1500) {
      ESP.restart();
    }

    return;
  }

  for (unsigned id = 8; id < 12; id++) {
    uint16_t value;

    if (!fxQueues[id] ||
        xQueueReceive(fxQueues[id], &value, 0) != pdTRUE) {
      continue;
    }

    ZbHwConfig candidate = hwPending;
    uint16_t previous = 0;

    switch (id) {
      case 8:
        previous = candidate.pixels;
        candidate.pixels = value;
        break;

      case 9:
        previous = candidate.pin;
        candidate.pin = value;
        break;

      case 10:
        previous = candidate.order;
        candidate.order = value;
        break;

      case 11:
        previous = candidate.type;
        candidate.type = value;
        break;
    }

    if (!zbHwValid(candidate)) {
      Serial.printf(
        "WLED_HW: Rejected attr=%u value=%u\n",
        id, value
      );

      hwSyncAttribute(id, previous);
      continue;
    }

    hwPending = candidate;

    Serial.printf(
      "WLED_HW: Pending pixels=%u pin=%u order=%u type=%u\n",
      hwPending.pixels, hwPending.pin,
      hwPending.order, hwPending.type
    );
  }

  uint16_t policy;

  if (fxQueues[13] &&
      xQueueReceive(fxQueues[13], &policy, 0) == pdTRUE) {

    if (policy <= 2 && policy != bootPolicy) {
      Preferences p;

      if (p.begin("wledzb", false)) {
        bool ok = p.putUShort("bootPolicy", policy)
                  == sizeof(uint16_t);
        p.end();

        if (ok) {
          bootPolicy = policy;

          Serial.printf(
            "WLED_BOOT: Policy saved=%u\n", bootPolicy
          );
        }
      }
    }

    hwSyncAttribute(13, bootPolicy);
  }

  uint16_t apply;

  if (fxQueues[12] &&
      xQueueReceive(fxQueues[12], &apply, 0) == pdTRUE) {

    hwSyncAttribute(12, 0);

    if (apply == 1 && !hwApplyPending) {
      hwApplyPending = true;
      hwApplyStarted = millis();

      Serial.println("WLED_HW: Apply queued");
    }
  }

  if (!hwApplyPending) return;

  if (millis() - hwApplyStarted >= 45000) {
    hwApplyPending = false;
    Serial.println("WLED_HW: Apply timeout");
    return;
  }

  // Wait for light, transitions and NVS.
  if (bri != 0 || transitionActive || !settingsSaved) {
    return;
  }

  if (hwPending.pin != hwActive.pin &&
      PinManager::isPinAllocated(hwPending.pin)) {

    hwApplyPending = false;
    Serial.println("WLED_HW: GPIO already allocated");
    return;
  }

  if (!zbHwSave(hwPending)) {
    hwApplyPending = false;
    Serial.println("WLED_HW: Save failed");
    return;
  }

  Serial.println("WLED_HW: Configuration saved, restarting");

  hwApplyPending = false;
  hwRestartPending = true;
  hwRestartTime = millis();
}
