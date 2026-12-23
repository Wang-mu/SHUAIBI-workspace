# ESP-IDF requires a component named "main" at the project root.
# This directory is only the build entry. All source code, including the
# chip adapters, lives under User/.

set(TEMPLATE_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../..")
set(USER_ROOT     "${TEMPLATE_ROOT}/User")

# IDF 计算组件依赖时会以脚本模式(-P)include 本文件，该模式不支持
# CONFIGURE_DEPENDS；正常构建时启用它，让新增文件自动触发重新配置。
if(CMAKE_SCRIPT_MODE_FILE)
    file(GLOB_RECURSE user_srcs "${USER_ROOT}/*.c")
    file(GLOB_RECURSE user_headers "${USER_ROOT}/*.h")
else()
    file(GLOB_RECURSE user_srcs    CONFIGURE_DEPENDS "${USER_ROOT}/*.c")
    file(GLOB_RECURSE user_headers CONFIGURE_DEPENDS "${USER_ROOT}/*.h")
endif()

# 自动把每个含头文件的目录加入 include 路径。
# 新增 .h 到 User/ 任意目录后，下次编译自动生效，无需手改本文件。
set(user_include_dirs "")
foreach(header ${user_headers})
    get_filename_component(header_dir "${header}" DIRECTORY)
    list(APPEND user_include_dirs "${header_dir}")
endforeach()
if(user_include_dirs)
    list(REMOVE_DUPLICATES user_include_dirs)
endif()

idf_component_register(
    SRCS ${user_srcs}
    INCLUDE_DIRS ${user_include_dirs}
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
        app_update
)
