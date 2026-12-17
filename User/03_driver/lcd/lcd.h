#ifndef LCD_H
#define LCD_H

#include <stddef.h>
#include <stdint.h>
#include "hal_gpio.h"
#include "hal_spi.h"
#include "hal_types.h"

/* ============================== SPI LCD 驱动 ==============================
 *
 * 只负责“面板控制器 + 像素写入”：
 *   - 内置 ST7789V、ILI9341 初始化流程；
 *   - 支持 CUSTOM，用板级配置传入自定义初始化表；
 *   - 支持窗口设置、RGB565 连续流式写入和区域填充。
 *
 * 分辨率、偏移、方向、反色和引脚都由 lcd_config_t 决定，驱动不写死屏幕型号。
 * 驱动只通过 HAL SPI/GPIO 访问硬件，不包含任何 ESP-IDF 头文件。
 * ========================================================================== */

typedef enum
{
    LCD_CONTROLLER_AUTO = 0,
    LCD_CONTROLLER_ST7789V,
    LCD_CONTROLLER_ILI9341,
    LCD_CONTROLLER_CUSTOM
} lcd_controller_t;

/* RGB565 常用颜色 */
#define LCD_COLOR_BLACK   0x0000U
#define LCD_COLOR_WHITE   0xFFFFU
#define LCD_COLOR_RED     0xF800U
#define LCD_COLOR_GREEN   0x07E0U
#define LCD_COLOR_BLUE    0x001FU

#define LCD_INIT_DATA_MAX_LENGTH 16U

/* 单条初始化命令；data 最多 16 字节，覆盖常见 SPI LCD 寄存器参数。 */
typedef struct
{
    uint8_t command;
    uint8_t length;
    uint8_t data[LCD_INIT_DATA_MAX_LENGTH];
    uint16_t delay_ms;
} lcd_init_command_t;

typedef struct
{
    lcd_controller_t controller;
    lcd_controller_t auto_fallback; /**< AUTO 识别失败时使用的内置控制器 */

    uint16_t width;      /**< 当前方向下的可见宽度 */
    uint16_t height;     /**< 当前方向下的可见高度 */
    uint16_t x_offset;   /**< 当前方向下的 X 偏移 */
    uint16_t y_offset;   /**< 当前方向下的 Y 偏移 */
    uint8_t madctl;      /**< MADCTL：方向与 RGB/BGR 顺序 */
    uint8_t invert_colors;

    const lcd_init_command_t *custom_init; /**< CUSTOM 控制器的初始化表 */
    size_t custom_init_count;

    hal_spi_bus_config_t spi_bus;
    hal_spi_device_config_t spi_device;

    hal_gpio_config_t cs;      /**< 片选 */
    hal_gpio_t dc;             /**< 数据/命令选择：低=命令，高=数据 */
    hal_gpio_config_t reset;   /**< 复位 */
} lcd_config_t;

typedef struct
{
    lcd_config_t config;
    hal_spi_t spi;
    uint8_t controller_id[4];
    uint8_t controller_id_valid;
    uint8_t initialized;
} lcd_t;

/**
 * @brief 初始化 LCD：GPIO、SPI、硬复位、控制器初始化与开显示。
 * @param lcd 设备句柄，不能为 NULL。
 * @param config 设备配置，不能为 NULL。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t lcd_init(lcd_t *lcd, const lcd_config_t *config);

/**
 * @brief 关闭显示并释放 SPI/GPIO 资源。
 * @param lcd 已初始化的设备句柄。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t lcd_deinit(lcd_t *lcd);

/**
 * @brief 设置写入窗口并进入连续像素写入状态（CS 保持有效）。
 *
 * 调用成功后必须调用 lcd_end_write() 释放片选；期间可多次调用
 * lcd_write_rgb565() 写入窗口内的连续像素。
 *
 * @param lcd 已初始化的设备句柄。
 * @param x 窗口左上角 X 坐标。
 * @param y 窗口左上角 Y 坐标。
 * @param width 窗口宽度（像素），必须大于 0。
 * @param height 窗口高度（像素），必须大于 0。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t lcd_begin_write(lcd_t *lcd,
                             uint16_t x,
                             uint16_t y,
                             uint16_t width,
                             uint16_t height);

/**
 * @brief 向当前窗口写入连续 RGB565 像素。
 *
 * 输入数组每个元素是逻辑颜色值（例如红色为 0xF800），驱动会自动按面板要求的
 * 高字节在前顺序发送；数据不得超出 lcd_begin_write() 设置的窗口总像素数。
 *
 * @param lcd 已初始化的设备句柄，且处于写入状态。
 * @param pixels RGB565 像素数组，不能为 NULL（count 为 0 时可为 NULL）。
 * @param count 像素个数。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t lcd_write_rgb565(lcd_t *lcd, const uint16_t *pixels, uint32_t count);

/**
 * @brief 结束连续像素写入并释放片选。
 * @param lcd 已初始化的设备句柄。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t lcd_end_write(lcd_t *lcd);

/**
 * @brief 用指定 RGB565 颜色填充整个屏幕。
 * @param lcd 已初始化的设备句柄。
 * @param color RGB565 颜色值。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t lcd_fill_screen(lcd_t *lcd, uint16_t color);

/**
 * @brief 用指定 RGB565 颜色填充矩形区域。
 * @param lcd 已初始化的设备句柄。
 * @param x 左上角 X 坐标。
 * @param y 左上角 Y 坐标。
 * @param width 区域宽度（像素），必须大于 0。
 * @param height 区域高度（像素），必须大于 0。
 * @param color RGB565 颜色值。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t lcd_fill_rect(lcd_t *lcd,
                           uint16_t x,
                           uint16_t y,
                           uint16_t width,
                           uint16_t height,
                           uint16_t color);

#endif /* LCD_H */
