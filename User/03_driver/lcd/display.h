#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdint.h>
#include "lcd.h"

/* ============================ 通用显示设备 ============================
 *
 * 上层只面对 display_t、image_t 和显示区域/适配方式，不接触控制器命令、
 * 像素字节序、显存窗口或引脚。底层通过 lcd_t 驱动具体 SPI LCD 面板。
 *
 * 所有绘制都采用“按条带/小块流式写入”，不要求分配整屏帧缓冲。
 * ====================================================================== */

typedef enum
{
    IMAGE_FORMAT_RGB565 = 0, /**< uint16_t 逻辑颜色数组，例如红色为 0xF800 */
    IMAGE_FORMAT_RGB565_BE,  /**< 原始字节流，高字节在前 */
    IMAGE_FORMAT_RGB888      /**< R、G、B 各 1 字节 */
} image_format_t;

typedef struct
{
    const void *pixels;
    uint16_t width;
    uint16_t height;
    uint32_t stride;              /**< 每行字节数；0 表示紧密排列 */
    image_format_t format;
    uint16_t transparent_color;   /**< RGB565 透明色 */
    uint8_t has_transparent_color;
} image_t;

typedef enum
{
    DISPLAY_FIT_NONE = 0,  /**< 保持原尺寸，画在 x、y 处；越界部分自动裁剪 */
    DISPLAY_FIT_CONTAIN,   /**< 等比缩放并完整显示在屏幕内，居中 */
    DISPLAY_FIT_COVER,     /**< 等比缩放铺满屏幕，居中裁剪 */
    DISPLAY_FIT_STRETCH    /**< 拉伸铺满屏幕，不保持宽高比 */
} display_fit_t;

typedef struct
{
    int32_t x;
    int32_t y;
    display_fit_t fit;
    uint8_t has_background;     /**< 1: 透明像素用 background_color 填充 */
    uint16_t background_color;  /**< RGB565 背景色 */
} display_draw_options_t;

typedef struct
{
    uint16_t width;
    uint16_t height;
    lcd_controller_t controller;
    uint8_t controller_id[4];
    uint8_t controller_id_valid;
} display_info_t;

typedef struct
{
    int32_t center_x;
    int32_t center_y;
    int32_t radius_x;
    int32_t radius_y;
    int32_t glow_width;        /**< 椭圆向外发光宽度（像素）；0 表示不发光 */
    uint16_t core_color;       /**< 椭圆核心颜色（RGB565） */
    uint16_t glow_color;       /**< 靠近椭圆边缘的发光颜色（RGB565） */
    uint16_t background_color; /**< 发光渐隐到的背景色，同时填充外包围盒 */
} display_glow_ellipse_t;

typedef struct
{
    lcd_config_t lcd;
} display_config_t;

typedef struct
{
    lcd_t lcd;
    uint16_t width;
    uint16_t height;
    uint8_t initialized;
} display_t;

/**
 * @brief 初始化显示设备。
 * @param display 显示句柄，不能为 NULL。
 * @param config 由板级配置生成的设备配置，不能为 NULL。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t display_init(display_t *display, const display_config_t *config);

/**
 * @brief 关闭显示并释放底层资源。
 * @param display 已初始化的显示句柄。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t display_deinit(display_t *display);

/**
 * @brief 获取当前分辨率及底层控制器诊断信息。
 * @param display 已初始化的显示句柄。
 * @param info 输出信息，不能为 NULL。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t display_get_info(const display_t *display, display_info_t *info);

/**
 * @brief 获取控制器名称，用于日志诊断。
 * @param controller 控制器枚举。
 * @return 静态字符串，不会为 NULL。
 */
const char *display_controller_name(lcd_controller_t controller);

/**
 * @brief 用 RGB565 颜色清屏。
 * @param display 已初始化的显示句柄。
 * @param color RGB565 颜色值。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t display_clear(display_t *display, uint16_t color);

/**
 * @brief 用 RGB565 颜色填充矩形，自动裁剪到屏幕范围。
 * @param display 已初始化的显示句柄。
 * @param x 左上角 X 坐标，可为负。
 * @param y 左上角 Y 坐标，可为负。
 * @param width 矩形宽度，必须大于 0。
 * @param height 矩形高度，必须大于 0。
 * @param color RGB565 颜色值。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t display_fill_rect(display_t *display,
                               int32_t x,
                               int32_t y,
                               int32_t width,
                               int32_t height,
                               uint16_t color);

/**
 * @brief 用 RGB565 颜色填充椭圆，自动裁剪到屏幕范围。
 * @param display 已初始化的显示句柄。
 * @param center_x 椭圆中心 X 坐标。
 * @param center_y 椭圆中心 Y 坐标。
 * @param radius_x 水平半径，必须大于 0。
 * @param radius_y 垂直半径，必须大于 0。
 * @param color RGB565 颜色值。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t display_fill_ellipse(display_t *display,
                                  int32_t center_x,
                                  int32_t center_y,
                                  int32_t radius_x,
                                  int32_t radius_y,
                                  uint16_t color);

/**
 * @brief 用 RGB565 颜色填充圆形，自动裁剪到屏幕范围。
 * @param display 已初始化的显示句柄。
 * @param center_x 圆心 X 坐标。
 * @param center_y 圆心 Y 坐标。
 * @param radius 半径，必须大于 0。
 * @param color RGB565 颜色值。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t display_fill_circle(display_t *display,
                                 int32_t center_x,
                                 int32_t center_y,
                                 int32_t radius,
                                 uint16_t color);

/**
 * @brief 绘制带平滑边缘和柔和向外发光的椭圆。
 *
 * 只写入椭圆及其发光范围的包围盒：包围盒内先以 background_color 为底，
 * 再按到椭圆边缘的距离混合 glow_color 与 core_color。适合实时程序化绘制，
 * 不需要图片素材或帧缓冲区；外包围盒超出屏幕的部分自动裁剪。
 *
 * @param display 已初始化的显示句柄。
 * @param ellipse 柔光椭圆参数，不能为 NULL。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t display_fill_glow_ellipse(display_t *display,
                                       const display_glow_ellipse_t *ellipse);

/**
 * @brief 以原始尺寸绘制图片，左上角位于 (x, y)，自动裁剪。
 * @param display 已初始化的显示句柄。
 * @param image 图片描述符，不能为 NULL。
 * @param x 目标左上角 X 坐标，可为负。
 * @param y 目标左上角 Y 坐标，可为负。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t display_draw_image(display_t *display,
                                const image_t *image,
                                int32_t x,
                                int32_t y);

/**
 * @brief 按指定适配方式绘制图片。
 *
 * - DISPLAY_FIT_NONE：使用 options->x / options->y；
 * - 其他适配方式：忽略 x / y，在整屏范围内居中缩放；
 * - 支持二值透明色：无背景时跳过透明像素，有背景时与背景色合成。
 *
 * @param display 已初始化的显示句柄。
 * @param image 图片描述符，不能为 NULL。
 * @param options 绘制选项；传 NULL 等价于原尺寸画在 (0, 0)。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t display_draw_image_ex(display_t *display,
                                   const image_t *image,
                                   const display_draw_options_t *options);

#endif /* DISPLAY_H */
