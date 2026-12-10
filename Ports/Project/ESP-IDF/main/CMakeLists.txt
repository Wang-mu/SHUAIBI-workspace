# ESP-IDF requires a component named "main" at the project root.
# This directory is only the build entry. All source code, including the
# chip adapters, lives under User/.

set(TEMPLATE_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../..")
set(USER_ROOT     "${TEMPLATE_ROOT}/User")

file(GLOB_RECURSE user_srcs "${USER_ROOT}/*.c")

idf_component_register(
    SRCS ${user_srcs}
    INCLUDE_DIRS
        "${USER_ROOT}/00_app"
        "${USER_ROOT}/01_service"
        "${USER_ROOT}/02_board"
        "${USER_ROOT}/03_driver/encoder"
        "${USER_ROOT}/03_driver/key"
        "${USER_ROOT}/03_driver/led"
        "${USER_ROOT}/03_driver/timer"
        "${USER_ROOT}/03_driver/uart"
        "${USER_ROOT}/03_driver/wifi_native"
        "${USER_ROOT}/04_hal/hal_api"
        "${USER_ROOT}/04_hal/impl_esp32"
        "${USER_ROOT}/05_system"
        "${USER_ROOT}/06_os/osal"
        "${USER_ROOT}/07_components/logger/00_interface"
    REQUIRES
        freertos
        driver
        esp_timer
        esp_wifi
        esp_netif
        esp_event
        nvs_flash
        esp_rom
        esp_system
)
