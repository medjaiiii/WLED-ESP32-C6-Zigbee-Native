#pragma once
#ifdef WLED_ZB_OTA
#include <Zigbee.h>
#include "wled_zb_ota_version.h"

constexpr uint16_t OTA_VENDOR = 0xfff1; // private test deployment only
constexpr uint16_t OTA_IMAGE = 0xc604;
constexpr uint32_t OTA_SLOT_SIZE = 0x1e0000;

void wledOtaBoot();
bool wledOtaRegister(ZigbeeEP &ep);
void wledOtaTick();
#endif
