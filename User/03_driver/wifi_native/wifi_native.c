#include "wifi_native.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include <stdio.h>
#include <string.h>

static uint8_t s_initialized;
static volatile uint8_t s_connected;
static char s_ip[16] = "0.0.0.0";

static void wifi_native_event(void *argument,
                              esp_event_base_t base,
                              int32_t event_id,
                              void *event_data)
{
    (void)argument;

    if (base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START)
    {
        (void)esp_wifi_connect();
    }
    else if (base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED)
    {
        s_connected = 0U;
        (void)esp_wifi_connect();
    }
    else if (base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
    {
        const ip_event_got_ip_t *event = (const ip_event_got_ip_t *)event_data;

        snprintf(s_ip, sizeof(s_ip), IPSTR, IP2STR(&event->ip_info.ip));
        s_connected = 1U;
    }
}

hal_status_t wifi_native_init(void)
{
    wifi_init_config_t wifi_config = WIFI_INIT_CONFIG_DEFAULT();
    esp_err_t result;

    if (s_initialized != 0U)
    {
        return HAL_STATUS_OK;
    }

    result = nvs_flash_init();
    if (result == ESP_ERR_NVS_NO_FREE_PAGES || result == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        (void)nvs_flash_erase();
        result = nvs_flash_init();
    }
    if (result != ESP_OK)
    {
        return HAL_STATUS_ERROR;
    }

    result = esp_netif_init();
    if (result != ESP_OK && result != ESP_ERR_INVALID_STATE)
    {
        return HAL_STATUS_ERROR;
    }

    result = esp_event_loop_create_default();
    if (result != ESP_OK && result != ESP_ERR_INVALID_STATE)
    {
        return HAL_STATUS_ERROR;
    }

    if (esp_netif_create_default_wifi_sta() == NULL)
    {
        return HAL_STATUS_ERROR;
    }

    if (esp_wifi_init(&wifi_config) != ESP_OK)
    {
        return HAL_STATUS_ERROR;
    }

    if (esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_native_event, NULL) != ESP_OK)
    {
        return HAL_STATUS_ERROR;
    }

    if (esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_native_event, NULL) != ESP_OK)
    {
        return HAL_STATUS_ERROR;
    }

    if (esp_wifi_set_storage(WIFI_STORAGE_RAM) != ESP_OK)
    {
        return HAL_STATUS_ERROR;
    }

    if (esp_wifi_set_mode(WIFI_MODE_STA) != ESP_OK)
    {
        return HAL_STATUS_ERROR;
    }

    if (esp_wifi_start() != ESP_OK)
    {
        return HAL_STATUS_ERROR;
    }

    s_initialized = 1U;
    return HAL_STATUS_OK;
}

hal_status_t wifi_native_connect(const char *ssid, const char *password)
{
    wifi_config_t config;

    if (s_initialized == 0U || ssid == NULL || ssid[0] == '\0')
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    memset(&config, 0, sizeof(config));
    (void)snprintf((char *)config.sta.ssid, sizeof(config.sta.ssid), "%s", ssid);
    if (password != NULL)
    {
        (void)snprintf((char *)config.sta.password,
                       sizeof(config.sta.password),
                       "%s",
                       password);
    }

    if (esp_wifi_set_config(WIFI_IF_STA, &config) != ESP_OK)
    {
        return HAL_STATUS_ERROR;
    }

    s_connected = 0U;
    (void)esp_wifi_connect();
    return HAL_STATUS_OK;
}

uint8_t wifi_native_is_connected(void)
{
    return s_connected;
}

const char *wifi_native_get_ip(void)
{
    return s_ip;
}
