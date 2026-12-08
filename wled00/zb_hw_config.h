#pragma once

#include <Preferences.h>

struct ZbHwConfig {
  uint16_t pixels;
  uint16_t pin;
  uint16_t order;
  uint16_t type;
};

static inline bool zbHwPinValid(uint16_t pin)
{
  switch (pin) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 6:
    case 7:
    case 10:
    case 11:
      return true;

    default:
      return false;
  }
}

static inline bool zbHwTypeValid(uint16_t type)
{
  return type == TYPE_WS2812_RGB ||
         type == TYPE_WS2811_400KHZ ||
         type == TYPE_SK6812_RGBW;
}

static inline bool zbHwValid(const ZbHwConfig &c)
{
  return c.pixels >= 1 &&
         c.pixels <= 512 &&
         c.pixels <= MAX_LEDS_PER_BUS &&
         zbHwPinValid(c.pin) &&
         c.order <= COL_ORDER_MAX &&
         zbHwTypeValid(c.type);
}

static inline bool zbHwLoad(ZbHwConfig &c)
{
  Preferences p;

  if (!p.begin("wledzb", true)) return false;

  bool ok =
    p.getBytesLength("hardware") == sizeof(c) &&
    p.getBytes("hardware", &c, sizeof(c)) == sizeof(c);

  p.end();

  return ok && zbHwValid(c);
}

static inline bool zbHwSave(const ZbHwConfig &c)
{
  if (!zbHwValid(c)) return false;

  Preferences p;

  if (!p.begin("wledzb", false)) return false;

  bool ok =
    p.putBytes("hardware", &c, sizeof(c)) == sizeof(c);

  p.end();

  return ok;
}

static inline void zbHwOverrideBoot()
{
  ZbHwConfig c;

  if (!zbHwLoad(c)) return;

  if (PinManager::isPinAllocated(c.pin)) {
    Serial.println("WLED_HW: Boot GPIO conflict");
    return;
  }

  if (busConfigs.size() != 1) {
    Serial.println("WLED_HW: Expected one output");
    return;
  }

  auto &bc = busConfigs.front();

  bc.count = c.pixels;
  bc.pins[0] = c.pin;
  bc.colorOrder = c.order;
  bc.type = c.type;
  bc.start = 0;
  bc.skipAmount = 0;

  Serial.printf(
    "WLED_HW: Boot pixels=%u pin=%u order=%u type=%u\n",
    c.pixels, c.pin, c.order, c.type
  );
}
