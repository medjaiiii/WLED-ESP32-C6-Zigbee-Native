#pragma once

// Attributes 4..7:
// ON mode, OFF mode, ON duration, OFF duration

static uint16_t powerValues[4] = {
  1, 1, 2000, 2000
};

static bool powerDirty = false;
static uint32_t powerChangedAt = 0;

static bool powerValid(unsigned id, uint16_t value)
{
  if (id < 2) return value <= 5;
  if (id < 4) return value <= 15000;
  return false;
}

static void powerInit()
{
  Preferences p;

  if (p.begin("wledzb", true)) {
    if (p.getBytesLength("power") == sizeof(powerValues)) {
      p.getBytes("power", powerValues, sizeof(powerValues));
    }
    p.end();
  }

  for (unsigned i = 0; i < 4; i++) {
    if (!powerValid(i, powerValues[i])) {
      powerValues[i] = i < 2 ? 1 : 2000;
    }

    fxInitial[i + 4] = powerValues[i];
    fxQueues[i + 4] = xQueueCreate(1, sizeof(uint16_t));
  }

  Serial.printf(
    "WLED_POWER: Restored ON=%u OFF=%u IN=%u OUT=%u\n",
    powerValues[0], powerValues[1],
    powerValues[2], powerValues[3]
  );
}

static void powerTick()
{
  for (unsigned i = 0; i < 4; i++) {
    uint16_t value;

    if (!fxQueues[i + 4] ||
        xQueueReceive(fxQueues[i + 4], &value, 0) != pdTRUE) {
      continue;
    }

    if (!powerValid(i, value)) {
      Serial.printf("WLED_POWER: Invalid value %u\n", value);

      if (esp_zb_lock_acquire(pdMS_TO_TICKS(20))) {
        esp_zb_zcl_set_attribute_val(
          10, WLED_FX_CLUSTER,
          ESP_ZB_ZCL_CLUSTER_SERVER_ROLE,
          i + 4, &powerValues[i], false
        );
        esp_zb_lock_release();
      }

      continue;
    }

    if (powerValues[i] == value) continue;

    powerValues[i] = value;
    powerDirty = true;
    powerChangedAt = millis();

    Serial.printf(
      "WLED_POWER: ON=%u OFF=%u IN=%u OUT=%u\n",
      powerValues[0], powerValues[1],
      powerValues[2], powerValues[3]
    );
  }

  if (powerDirty && millis() - powerChangedAt >= 5000) {
    Preferences p;

    if (p.begin("wledzb", false)) {
      size_t written = p.putBytes(
        "power", powerValues, sizeof(powerValues)
      );
      p.end();

      if (written == sizeof(powerValues)) {
        powerDirty = false;
        Serial.println("WLED_POWER: Settings saved");
      }
    }

    powerChangedAt = millis();
  }
}

static uint16_t powerTransition(bool on)
{
  const uint16_t mode = powerValues[on ? 0 : 1];
  const uint16_t duration = powerValues[on ? 2 : 3];

  switch (mode) {
    case 2:
      blendingStyle = BLEND_STYLE_SWIPE_RIGHT;
      break;

    case 3:
      blendingStyle = BLEND_STYLE_SWIPE_LEFT;
      break;

    case 4:
      blendingStyle = BLEND_STYLE_INSIDE_OUT;
      break;

    case 5:
      blendingStyle = BLEND_STYLE_OUTSIDE_IN;
      break;

    default:
      blendingStyle = BLEND_STYLE_FADE;
      break;
  }

  Serial.printf(
    "WLED_POWER: %s mode=%u duration=%u\n",
    on ? "ON" : "OFF",
    mode, mode == 0 ? 0 : duration
  );

  return mode == 0 ? 0 : duration;
}
