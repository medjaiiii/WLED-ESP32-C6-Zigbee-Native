#pragma once

struct ZbExtraConfig {
  uint16_t reverse;
  uint16_t currentLimit;
  uint32_t color2;
  uint32_t color3;
};

static ZbExtraConfig extraValues;
static uint32_t rgbInitial[3] = {};
static QueueHandle_t rgbQueues[3] = {};

static bool extraDirty = false;
static uint32_t extraChangedAt = 0;
static bool primarySyncPending = false;
static uint32_t primaryRGB = 0;

static void extraInit()
{
  Segment &seg = strip.getMainSegment();
  Bus *bus = BusManager::getBus(0);

  extraValues.reverse = bus && bus->isReversed();
  extraValues.currentLimit = BusManager::ablMilliampsMax();
  extraValues.color2 = seg.colors[1] & 0xFFFFFFUL;
  extraValues.color3 = seg.colors[2] & 0xFFFFFFUL;

  Preferences p;

  if (p.begin("wledzb", true)) {
    if (p.getBytesLength("extra") == sizeof(extraValues)) {
      p.getBytes("extra", &extraValues, sizeof(extraValues));
    }
    p.end();
  }

  if (extraValues.reverse > 1) extraValues.reverse = 0;

  if (extraValues.currentLimit > 10000 ||
      (extraValues.currentLimit > 0 &&
       extraValues.currentLimit < 200)) {
    extraValues.currentLimit = 0;
  }

  extraValues.color2 &= 0xFFFFFFUL;
  extraValues.color3 &= 0xFFFFFFUL;

  fxInitial[14] = extraValues.reverse;
  fxInitial[15] = extraValues.currentLimit;

  fxQueues[14] = xQueueCreate(1, sizeof(uint16_t));
  fxQueues[15] = xQueueCreate(1, sizeof(uint16_t));

  primaryRGB = RGBW32(target.r, target.g, target.b, 0);

  rgbInitial[0] = primaryRGB;
  rgbInitial[1] = extraValues.color2;
  rgbInitial[2] = extraValues.color3;

  for (unsigned i = 0; i < 3; i++) {
    rgbQueues[i] = xQueueCreate(1, sizeof(uint32_t));
  }

  Serial.printf(
    "WLED_EXTRA: Restored REV=%u ABL=%u C1=#%06lX C2=#%06lX C3=#%06lX\n",
    extraValues.reverse,
    extraValues.currentLimit,
    (unsigned long)primaryRGB,
    (unsigned long)extraValues.color2,
    (unsigned long)extraValues.color3
  );
}

static bool extraSyncRgb(uint16_t id, uint32_t value)
{
  if (!Zigbee.connected()) return false;
  if (!esp_zb_lock_acquire(pdMS_TO_TICKS(20))) return false;

  auto status = esp_zb_zcl_set_attribute_val(
    10, WLED_FX_CLUSTER,
    ESP_ZB_ZCL_CLUSTER_SERVER_ROLE,
    id, &value, false
  );

  esp_zb_lock_release();

  return status == ESP_ZB_ZCL_STATUS_SUCCESS;
}

static void extraApply()
{
  Segment &seg = strip.getMainSegment();
  Bus *bus = BusManager::getBus(0);

  if (bus) {
    bus->setReversed(extraValues.reverse != 0);
  }

  BusManager::setMilliampsMax(extraValues.currentLimit);
  BusManager::initializeABL();

  seg.setColor(1, extraValues.color2);
  seg.setColor(2, extraValues.color3);

  strip.trigger();

  Serial.printf(
    "WLED_EXTRA: REV=%u ABL=%u C2=#%06lX C3=#%06lX\n",
    extraValues.reverse,
    extraValues.currentLimit,
    (unsigned long)extraValues.color2,
    (unsigned long)extraValues.color3
  );
}

static void extraTick()
{
  static bool first = true;
  bool changed = first;
  first = false;

  for (unsigned id = 14; id < 16; id++) {
    uint16_t value;

    if (!fxQueues[id] ||
        xQueueReceive(fxQueues[id], &value, 0) != pdTRUE) {
      continue;
    }

    uint16_t &current = id == 14
      ? extraValues.reverse
      : extraValues.currentLimit;

    bool valid = id == 14
      ? value <= 1
      : (value == 0 || (value >= 200 && value <= 10000));

    if (!valid) {
      hwSyncAttribute(id, current);
      continue;
    }

    if (value != current) {
      current = value;
      changed = true;
      extraDirty = true;
      extraChangedAt = millis();
    }
  }

  for (unsigned i = 1; i < 3; i++) {
    uint32_t value;

    if (!rgbQueues[i] ||
        xQueueReceive(rgbQueues[i], &value, 0) != pdTRUE) {
      continue;
    }

    uint32_t &current = i == 1
      ? extraValues.color2
      : extraValues.color3;

    if (value > 0xFFFFFFUL) {
      extraSyncRgb(16 + i, current);
      continue;
    }

    if (value != current) {
      current = value;
      changed = true;
      extraDirty = true;
      extraChangedAt = millis();
    }
  }

  if (changed) extraApply();

  uint32_t actual = RGBW32(target.r, target.g, target.b, 0);

  if (actual != primaryRGB) {
    primaryRGB = actual;
    primarySyncPending = true;
  }

  if (primarySyncPending && extraSyncRgb(16, primaryRGB)) {
    primarySyncPending = false;
  }

  if (extraDirty && millis() - extraChangedAt >= 5000) {
    Preferences p;

    if (p.begin("wledzb", false)) {
      size_t written = p.putBytes(
        "extra", &extraValues, sizeof(extraValues)
      );
      p.end();

      if (written == sizeof(extraValues)) {
        extraDirty = false;
        Serial.println("WLED_EXTRA: Settings saved");
      }
    }

    extraChangedAt = millis();
  }
}
