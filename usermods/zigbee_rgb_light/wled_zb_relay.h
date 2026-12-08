#pragma once

#include <driver/gpio.h>

extern uint16_t wledZbRelayOnDelay;
extern uint16_t wledZbRelayOffDelay;

struct ZbRelayConfig {
  uint16_t enabled;
  uint16_t pin;
  uint16_t activeHigh;
  uint16_t onDelay;
  uint16_t offDelay;
};

static ZbRelayConfig relayValues = {
  0, 6, 1, 100, 300
};

static bool relayPinValid(uint16_t pin)
{
  return pin == 6 || pin == 7 ||
         pin == 10 || pin == 11;
}

static bool relayValid(const ZbRelayConfig &c)
{
  return c.enabled <= 1 &&
         relayPinValid(c.pin) &&
         c.activeHigh <= 1 &&
         c.onDelay <= 2000 &&
         c.offDelay <= 2000;
}

static bool relaySave(const ZbRelayConfig &c)
{
  Preferences p;

  if (!p.begin("wledzb", false)) return false;

  bool ok = p.putBytes(
    "relay", &c, sizeof(c)
  ) == sizeof(c);

  p.end();
  return ok;
}

static bool relayReserve(const ZbRelayConfig &c)
{
  if (rlyPin >= 0 ||
      PinManager::isPinAllocated(c.pin)) {

    Serial.printf(
      "WLED_RELAY: GPIO%u conflict\n", c.pin
    );

    return false;
  }

  if (!PinManager::allocatePin(
        c.pin, true, PinOwner::Relay)) {
    return false;
  }

  // Set inactive output latch before enabling output.
  gpio_set_level(
    static_cast<gpio_num_t>(c.pin),
    !c.activeHigh
  );

  pinMode(c.pin, OUTPUT);
  digitalWrite(c.pin, !c.activeHigh);

  return true;
}

static void relayRelease(const ZbRelayConfig &c)
{
  digitalWrite(c.pin, !c.activeHigh);
  pinMode(c.pin, INPUT);

  PinManager::deallocatePin(
    c.pin, PinOwner::Relay
  );
}

static void relayActivate(const ZbRelayConfig &c)
{
  rlyPin = c.pin;
  rlyMde = c.activeHigh != 0;
  rlyOpenDrain = false;

  digitalWrite(rlyPin, !rlyMde);

  wledZbRelayOnDelay = c.onDelay;
  wledZbRelayOffDelay = c.offDelay;

  offMode = true;

  Serial.printf(
    "WLED_RELAY: Enabled GPIO%u active=%s\n",
    c.pin, c.activeHigh ? "HIGH" : "LOW"
  );
}

static void relayInit()
{
  Preferences p;

  if (p.begin("wledzb", true)) {

    ZbRelayConfig saved;

    if (p.getBytesLength("relay") == sizeof(saved) &&
        p.getBytes("relay", &saved, sizeof(saved))
          == sizeof(saved) &&
        relayValid(saved)) {

      relayValues = saved;
    }

    p.end();
  }

  if (relayValues.enabled) {
    if (relayReserve(relayValues)) {
      relayActivate(relayValues);
    } else {
      relayValues.enabled = 0;
      Serial.println("WLED_RELAY: Disabled due to conflict");
    }
  }

  fxInitial[19] = relayValues.enabled;
  fxInitial[20] = relayValues.pin;
  fxInitial[21] = relayValues.activeHigh;
  fxInitial[22] = relayValues.onDelay;
  fxInitial[23] = relayValues.offDelay;

  for (unsigned i = 19; i < 24; i++) {
    fxQueues[i] = xQueueCreate(1, sizeof(uint16_t));
  }

  Serial.printf(
    "WLED_RELAY: Restored EN=%u PIN=%u POL=%u IN=%u OUT=%u\n",
    relayValues.enabled,
    relayValues.pin,
    relayValues.activeHigh,
    relayValues.onDelay,
    relayValues.offDelay
  );
}

static void relayPrepareOn()
{
  if (!relayValues.enabled ||
      rlyPin < 0 || !offMode) return;

  Serial.printf(
    "WLED_RELAY: Power ON GPIO%u, wait %u ms\n",
    relayValues.pin,
    relayValues.onDelay
  );

  digitalWrite(rlyPin, rlyMde);

  if (relayValues.onDelay) {
    delay(relayValues.onDelay);
  }

  BusManager::on();

  lastOnTime = millis();
  offMode = false;
}

static void relayTick()
{
  for (unsigned id = 19; id < 24; id++) {

    uint16_t value;

    if (!fxQueues[id] ||
        xQueueReceive(fxQueues[id], &value, 0) != pdTRUE) {
      continue;
    }

    ZbRelayConfig candidate = relayValues;
    uint16_t previous = 0;

    switch (id) {
      case 19:
        previous = candidate.enabled;
        candidate.enabled = value;
        break;

      case 20:
        previous = candidate.pin;
        candidate.pin = value;
        break;

      case 21:
        previous = candidate.activeHigh;
        candidate.activeHigh = value;
        break;

      case 22:
        previous = candidate.onDelay;
        candidate.onDelay = value;
        break;

      case 23:
        previous = candidate.offDelay;
        candidate.offDelay = value;
        break;
    }

    if (value == previous) continue;

    if (!relayValid(candidate)) {
      hwSyncAttribute(id, previous);
      continue;
    }

    if (id <= 21 &&
        (bri != 0 || transitionActive || !offMode ||
         hwApplyPending || hwRestartPending)) {

      Serial.println("WLED_RELAY: Turn light off first");
      hwSyncAttribute(id, previous);
      continue;
    }

    if ((id == 20 || id == 21) &&
        relayValues.enabled) {

      Serial.println("WLED_RELAY: Disable relay first");
      hwSyncAttribute(id, previous);
      continue;
    }

    bool enabling =
      !relayValues.enabled && candidate.enabled;

    bool disabling =
      relayValues.enabled && !candidate.enabled;

    if (enabling && !relayReserve(candidate)) {
      hwSyncAttribute(id, previous);
      continue;
    }

    if (!relaySave(candidate)) {

      if (enabling) relayRelease(candidate);

      Serial.println("WLED_RELAY: Save failed");
      hwSyncAttribute(id, previous);
      continue;
    }

    if (disabling) {
      relayRelease(relayValues);
      rlyPin = -1;
    }

    relayValues = candidate;

    if (enabling) {
      relayActivate(relayValues);
    }

    if (relayValues.enabled) {
      wledZbRelayOnDelay = relayValues.onDelay;
      wledZbRelayOffDelay = relayValues.offDelay;
    }

    Serial.printf(
      "WLED_RELAY: Settings saved EN=%u PIN=%u POL=%u IN=%u OUT=%u\n",
      relayValues.enabled,
      relayValues.pin,
      relayValues.activeHigh,
      relayValues.onDelay,
      relayValues.offDelay
    );
  }
}
