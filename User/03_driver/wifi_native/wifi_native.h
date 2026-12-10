#ifndef WIFI_NATIVE_H
#define WIFI_NATIVE_H

#include <stdint.h>
#include "hal_types.h"

/* ========================== DRIVER WIFI（ESP32 原生） ==========================
 *
 * 与 STM32 工程里的 ESP8266 AT 驱动不同：ESP32 自带 WiFi，直接走 esp_wifi。
 * 接口只保留最小能力：初始化、连接 STA、查询状态和 IP。
 * ============================================================================ */

hal_status_t wifi_native_init(void);
hal_status_t wifi_native_connect(const char *ssid, const char *password);
uint8_t      wifi_native_is_connected(void);
const char  *wifi_native_get_ip(void);

#endif
