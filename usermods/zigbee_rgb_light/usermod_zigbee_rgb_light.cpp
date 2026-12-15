#include "wled.h"
#include <Zigbee.h>
#include <Preferences.h>
#include <freertos/queue.h>

struct NativeLightState {
  uint8_t on;
  uint8_t level;
  uint8_t r;
  uint8_t g;
  uint8_t b;
};

static NativeLightState target = {0, 100, 255, 180, 90};
static QueueHandle_t lightQueue = nullptr;
#include "wled_zb_fx.h"
static WledZigbeeLight zbLight(10);

static void onRgb(bool on, uint8_t r, uint8_t g,
                  uint8_t b, uint8_t level)
{
  NativeLightState next = {
    static_cast<uint8_t>(on), level, r, g, b
  };
  if (lightQueue) xQueueOverwrite(lightQueue, &next);
}

static void onHsv(bool on, uint8_t h,
                  uint8_t s, uint8_t level)
{
  float hue = (h % 254) * 6.0f / 254.0f;
  float sat = (s > 254 ? 254 : s) / 254.0f;

  int sector = (int)hue;
  float f = hue - sector;

  float p = 1.0f - sat;
  float q = 1.0f - sat * f;
  float t = 1.0f - sat * (1.0f - f);

  float r, g, b;

  switch (sector) {
    case 0: r=1; g=t; b=p; break;
    case 1: r=q; g=1; b=p; break;
    case 2: r=p; g=1; b=t; break;
    case 3: r=p; g=q; b=1; break;
    case 4: r=t; g=p; b=1; break;
    default: r=1; g=p; b=q; break;
  }

  uint8_t red   = (uint8_t)(r * 255 + 0.5f);
  uint8_t green = (uint8_t)(g * 255 + 0.5f);
  uint8_t blue  = (uint8_t)(b * 255 + 0.5f);

  Serial.printf(
    "ZB_HSV: H=%u S=%u BRI=%u -> RGB=%u,%u,%u\n",
    h, s, level, red, green, blue
  );

  onRgb(on, red, green, blue, level);
}

static void startZigbee(void *arg)
{
  NativeLightState initial = target;

  vTaskDelay(pdMS_TO_TICKS(5000));

  zbLight.setManufacturerAndModel(
    "Medjai", "WLED-ZB-C6"
  );

  zbLight.setLightColorCapabilities(
    ZIGBEE_COLOR_CAPABILITY_X_Y | ZIGBEE_COLOR_CAPABILITY_HUE_SATURATION
  );

  zbLight.onLightChangeRgb(onRgb);
  zbLight.onLightChangeHsv(onHsv);

  Serial.printf("WLED_FX: Cluster registered=%u\n",
                zbLight.addFxCluster());
  Serial.printf("WLED_ZB: Firmware version registered=%u\n",
                zbLight.addFirmwareVersion());

#ifdef WLED_ZB_OTA
  const bool otaEnabled = wledOtaRegister(zbLight);
#endif
  Zigbee.addEndpoint(&zbLight);
  #ifdef WLED_ZIGBEE_CHANNEL
  static_assert(
    WLED_ZIGBEE_CHANNEL >= 11 &&
    WLED_ZIGBEE_CHANNEL <= 26,
    "Invalid Zigbee channel"
  );

  Zigbee.setPrimaryChannelMask(
    1UL << WLED_ZIGBEE_CHANNEL
  );
#else
  Zigbee.setPrimaryChannelMask(
    ESP_ZB_TRANSCEIVER_ALL_CHANNELS_MASK
  );
#endif
  Zigbee.setScanDuration(4);

  esp_zb_cfg_t cfg = ZIGBEE_DEFAULT_ROUTER_CONFIG();
  cfg.nwk_cfg.zczr_cfg.max_children = 20;

  Serial.println("WLED_ZB: Starting native Zigbee");

  if (!Zigbee.begin(&cfg)) {
    Serial.println("WLED_ZB: Start failed");
    vTaskDelete(nullptr);
    return;
  }

  while (!Zigbee.connected()) {
    vTaskDelay(pdMS_TO_TICKS(500));
  }

  Serial.println("WLED_ZB: JOIN SUCCESS");

  if (esp_zb_lock_acquire(pdMS_TO_TICKS(1000))) {

    auto *cluster = esp_zb_zcl_get_cluster(
      10, 0xFCB0,
      ESP_ZB_ZCL_CLUSTER_SERVER_ROLE
    );

    Serial.printf(
      "FX_DIAG: Cluster 0xFCB0 exists=%u\n",
      cluster != nullptr
    );

    for (uint16_t i = 0; i < 4; i++) {
      auto *attr = esp_zb_zcl_get_attribute(
        10, 0xFCB0,
        ESP_ZB_ZCL_CLUSTER_SERVER_ROLE, i
      );

      Serial.printf(
        "FX_DIAG: Attribute %u exists=%u\n",
        i, attr != nullptr
      );
    }

    esp_zb_lock_release();

  } else {
    Serial.println("FX_DIAG: Lock failed");
  }

#ifdef WLED_ZB_OTA
  if (otaEnabled) zbLight.requestOTAUpdate();
#endif

  zbLight.setLight(
    initial.on, initial.level,
    initial.r, initial.g, initial.b
  );

  vTaskDelete(nullptr);
}

class ZigbeeNativeUsermod : public Usermod {
private:
  Preferences prefs;
  bool dirty = false;
  bool firstApply = true;
  uint32_t lastChange = 0;
  uint32_t heartbeat = 0;

  void applyState()
  {
    if (target.on) {
      relayPrepareOn();
    }

    const bool powerEdge =
      (bri != 0) != (target.on != 0);

    uint16_t duration = 2000;

    if (powerEdge) {
      duration = powerTransition(target.on != 0);
    } else {
      blendingStyle = BLEND_STYLE_FADE;
    }

    strip.setTransition(duration);
    jsonTransitionOnce = true;

    strip.getMainSegment().setColor(
      0, RGBW32(target.r, target.g, target.b, 0)
    );

    briLast = target.level ? target.level : 100;
    bri = target.on ? target.level : 0;

    stateChanged = true;
    stateUpdated(CALL_MODE_NO_NOTIFY);

    if (duration == 0) {
      strip.setTransition(transitionDelay);
    }

    Serial.printf(
      "WLED_ZB: ON=%u BRI=%u RGB=%u,%u,%u\n",
      target.on, target.level,
      target.r, target.g, target.b
    );
  }

public:
  void setup() override
  {
    Serial.begin(115200);
#ifdef WLED_ZB_OTA
    wledOtaBoot();
#endif
    Serial.printf("WLED Zigbee Native v%s\n", WLED_ZB_VERSION);

    if (prefs.begin("wledzb", true)) {
      if (prefs.getBytesLength("light") == sizeof(target)) {
        prefs.getBytes("light", &target, sizeof(target));
      }
      prefs.end();
    }

    fxInit();
    extraInit();
    relayInit();

    uint8_t previousOn = target.on;

    if (bootPolicy == 0) target.on = 0;
    if (bootPolicy == 1) target.on = 1;

    if (previousOn != target.on) {
      dirty = true;
      lastChange = millis();
    }

    Serial.printf(
      "WLED_BOOT: Policy=%u State=%u\n",
      bootPolicy, target.on
    );
    if (target.level == 0) target.level = 100;

    lightQueue = xQueueCreate(1, sizeof(NativeLightState));

    if (!lightQueue) {
      Serial.println("WLED_ZB: Queue allocation failed");
      return;
    }

    if (xTaskCreate(startZigbee, "zb_init", 8192,
                    nullptr, 3, nullptr) != pdPASS) {
      Serial.println("WLED_ZB: Task creation failed");
    }
  }

  void loop() override
  {
#ifdef WLED_ZB_OTA
    wledOtaTick();
#endif
    if (strip.isUpdating()) return;

    if (!transitionActive) {
      blendingStyle = BLEND_STYLE_FADE;
    }

    powerTick();
    fxTick();
    extraTick();
    relayTick();
    diagTick();

    if (firstApply) {
      firstApply = false;
      applyState();
    }

    NativeLightState next;

    if (lightQueue &&
        xQueueReceive(lightQueue, &next, 0) == pdTRUE) {

      if (hwApplyPending || hwRestartPending) {
        next = target;
      }

      if (!next.on || next.level == 0) {
        next.level = target.level ? target.level : 100;
      }

      if (memcmp(&target, &next, sizeof(target)) != 0) {
        target = next;
        applyState();
        lastChange = millis();
        dirty = true;
      }
    }

    uint32_t directColor;

    if (!hwApplyPending && !hwRestartPending &&
        Zigbee.connected() && rgbQueues[0] &&
        xQueueReceive(rgbQueues[0], &directColor, 0) == pdTRUE) {

      if (directColor <= 0xFFFFFFUL) {

        uint8_t r = (directColor >> 16) & 0xFF;
        uint8_t g = (directColor >> 8) & 0xFF;
        uint8_t b = directColor & 0xFF;

        Serial.printf(
          "WLED_RGB: Direct color #%06lX\n",
          (unsigned long)directColor
        );

        bool ok = zbLight.setLight(
          target.on, target.level, r, g, b
        );

        if (!ok) {
          Serial.println("WLED_RGB: Zigbee update failed");
        }

      } else {
        extraSyncRgb(16, primaryRGB);
      }
    }

    if (dirty && millis() - lastChange >= 5000) {
      if (prefs.begin("wledzb", false)) {
        size_t written = prefs.putBytes(
          "light", &target, sizeof(target)
        );
        prefs.end();

        if (written == sizeof(target)) {
          dirty = false;
          Serial.println("WLED_ZB: Settings saved");
        }
      }
      lastChange = millis();
    }

    hwTick(!dirty && !fxDirty && !powerDirty && !extraDirty && !extraDirty && !target.on);

    if (hwApplyPending && target.on) {
      Serial.println("WLED_HW: Turning light off");

      target.on = 0;
      applyState();

      dirty = true;
      lastChange = millis();

      if (Zigbee.connected()) {
        zbLight.setLightState(false);
      }
    }

    if (millis() - heartbeat >= 10000) {
      heartbeat = millis();
      Serial.printf(
        "WLED_ALIVE: uptime=%lu heap=%u connected=%u\n",
        (unsigned long)(millis()/1000),
        (unsigned)ESP.getFreeHeap(),
        (unsigned)Zigbee.connected()
      );
    }
  }

  uint16_t getId() override
  {
    return USERMOD_ID_ZIGBEE_RGB_LIGHT;
  }
};

static ZigbeeNativeUsermod nativeMod;

Usermod* getZigbeeRGBLightUsermod()
{
  return &nativeMod;
}










