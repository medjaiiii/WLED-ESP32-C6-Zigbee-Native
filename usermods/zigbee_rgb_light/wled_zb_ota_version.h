#pragma once
// Increment the last byte for every new alpha. The signer reads this marker from the binary.
#define WLED_OTA_BUILD 3
#define WLED_OTA_STR_INNER(x) #x
#define WLED_OTA_STR(x) WLED_OTA_STR_INNER(x)
static_assert(WLED_OTA_BUILD > 0 && WLED_OTA_BUILD < 256, "Invalid OTA build");
static constexpr char WLED_ZB_VERSION[] = "0.8.0-a" WLED_OTA_STR(WLED_OTA_BUILD);
static constexpr uint32_t OTA_VERSION = 0x00080000u | WLED_OTA_BUILD;
