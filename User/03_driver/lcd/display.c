#include "display.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define DISPLAY_STAGE_PIXELS 128U

static uint8_t display_bpp(image_format_t format)
{
    switch (format)
    {
        case IMAGE_FORMAT_RGB565:
        case IMAGE_FORMAT_RGB565_BE:
            return 2U;
        case IMAGE_FORMAT_RGB888:
            return 3U;
        default:
            return 0U;
    }
}

static hal_status_t display_validate_image(const image_t *image, uint32_t *stride)
{
    uint8_t bpp;
    uint64_t minimum_stride;
    uint64_t resolved_stride;
    uint64_t total_bytes;

    if (image == NULL || image->pixels == NULL || image->width == 0U ||
        image->height == 0U || stride == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    bpp = display_bpp(image->format);
    if (bpp == 0U)
    {
        return HAL_STATUS_UNSUPPORTED;
    }

    minimum_stride = (uint64_t)image->width * bpp;
    resolved_stride = (image->stride == 0U) ? minimum_stride : (uint64_t)image->stride;
    if (resolved_stride < minimum_stride || resolved_stride > UINT32_MAX)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    total_bytes = resolved_stride * image->height;
    if (total_bytes > UINT32_MAX)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    *stride = (uint32_t)resolved_stride;
    return HAL_STATUS_OK;
}

static uint16_t display_decode_pixel(const image_t *image,
                                     uint32_t stride,
                                     uint32_t x,
                                     uint32_t y)
{
    const uint8_t *row = (const uint8_t *)image->pixels + (size_t)y * stride;

    switch (image->format)
    {
        case IMAGE_FORMAT_RGB565:
        {
            uint16_t color = 0U;

            (void)memcpy(&color, row + (size_t)x * 2U, sizeof(color));
            return color;
        }
        case IMAGE_FORMAT_RGB565_BE:
        {
            const uint8_t *pixel = row + (size_t)x * 2U;

            return (uint16_t)(((uint16_t)pixel[0] << 8) | pixel[1]);
        }
        case IMAGE_FORMAT_RGB888:
        {
            const uint8_t *pixel = row + (size_t)x * 3U;

            return (uint16_t)((((uint16_t)pixel[0] & 0xF8U) << 8) |
                              (((uint16_t)pixel[1] & 0xFCU) << 3) |
                              ((uint16_t)pixel[2] >> 3));
        }
        default:
            return 0U;
    }
}

static int32_t display_center_offset(int32_t outer, int32_t inner)
{
    int32_t difference = outer - inner;

    if (difference >= 0)
    {
        return difference / 2;
    }
    return -((-difference + 1) / 2);
}

static uint32_t display_ceil_div_u64(uint64_t numerator, uint64_t denominator)
{
    return (uint32_t)((numerator + denominator - 1U) / denominator);
}

static hal_status_t display_layout_image(const display_t *display,
                                         const image_t *image,
                                         display_fit_t fit,
                                         int32_t requested_x,
                                         int32_t requested_y,
                                         int32_t *dst_x,
                                         int32_t *dst_y,
                                         int32_t *dst_width,
                                         int32_t *dst_height)
{
    uint64_t image_cross = (uint64_t)image->width * display->height;
    uint64_t screen_cross = (uint64_t)display->width * image->height;
    int32_t width;
    int32_t height;

    switch (fit)
    {
        case DISPLAY_FIT_NONE:
            *dst_x = requested_x;
            *dst_y = requested_y;
            *dst_width = image->width;
            *dst_height = image->height;
            return HAL_STATUS_OK;
        case DISPLAY_FIT_CONTAIN:
            if (image_cross >= screen_cross)
            {
                width = display->width;
                height = (int32_t)(((uint64_t)image->height * display->width) / image->width);
            }
            else
            {
                width = (int32_t)(((uint64_t)image->width * display->height) / image->height);
                height = display->height;
            }
            if (width < 1)
            {
                width = 1;
            }
            if (height < 1)
            {
                height = 1;
            }
            *dst_x = display_center_offset(display->width, width);
            *dst_y = display_center_offset(display->height, height);
            *dst_width = width;
            *dst_height = height;
            return HAL_STATUS_OK;
        case DISPLAY_FIT_COVER:
            if (image_cross >= screen_cross)
            {
                width = display_ceil_div_u64((uint64_t)image->width * display->height,
                                             image->height);
                height = display->height;
            }
            else
            {
                width = display->width;
                height = display_ceil_div_u64((uint64_t)image->height * display->width,
                                              image->width);
            }
            if (width < 1)
            {
                width = 1;
            }
            if (height < 1)
            {
                height = 1;
            }
            *dst_x = display_center_offset(display->width, width);
            *dst_y = display_center_offset(display->height, height);
            *dst_width = width;
            *dst_height = height;
            return HAL_STATUS_OK;
        case DISPLAY_FIT_STRETCH:
            *dst_x = 0;
            *dst_y = 0;
            *dst_width = display->width;
            *dst_height = display->height;
            return HAL_STATUS_OK;
        default:
            return HAL_STATUS_INVALID_ARGUMENT;
    }
}

static void display_fill_stage(const image_t *image,
                               uint32_t stride,
                               uint32_t source_y,
                               uint32_t dst_width,
                               uint32_t dst_x_offset,
                               uint32_t count,
                               uint8_t composite_background,
                               uint16_t background_color,
                               uint16_t *stage)
{
    uint32_t step_x = (uint32_t)(((uint64_t)image->width << 16) / dst_width);
    uint32_t source_x_fixed =
        (uint32_t)((((uint64_t)dst_x_offset * image->width) << 16) / dst_width);
    uint32_t i;

    for (i = 0U; i < count; i++)
    {
        uint32_t source_x = source_x_fixed >> 16;
        uint16_t color = display_decode_pixel(image, stride, source_x, source_y);

        if (composite_background != 0U && image->has_transparent_color != 0U &&
            color == image->transparent_color)
        {
            color = background_color;
        }
        stage[i] = color;
        source_x_fixed += step_x;
    }
}

static hal_status_t display_draw_full_rect(display_t *display,
                                           const image_t *image,
                                           uint32_t stride,
                                           uint32_t clip_x,
                                           uint32_t clip_y,
                                           uint32_t clip_width,
                                           uint32_t clip_height,
                                           uint32_t dst_width,
                                           uint32_t dst_height,
                                           uint32_t dst_x_offset,
                                           uint32_t dst_y_offset,
                                           uint8_t composite_background,
                                           uint16_t background_color)
{
    uint16_t stage[DISPLAY_STAGE_PIXELS];
    uint32_t row;
    hal_status_t status;

    status = lcd_begin_write(&display->lcd, (uint16_t)clip_x, (uint16_t)clip_y,
                             (uint16_t)clip_width, (uint16_t)clip_height);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    for (row = 0U; row < clip_height && status == HAL_STATUS_OK; row++)
    {
        uint32_t source_y =
            (uint32_t)(((uint64_t)(dst_y_offset + row) * image->height) / dst_height);
        uint32_t column = 0U;

        while (column < clip_width)
        {
            uint32_t chunk = clip_width - column;

            if (chunk > DISPLAY_STAGE_PIXELS)
            {
                chunk = DISPLAY_STAGE_PIXELS;
            }

            display_fill_stage(image, stride, source_y, dst_width,
                               dst_x_offset + column, chunk, composite_background,
                               background_color, stage);
            status = lcd_write_rgb565(&display->lcd, stage, chunk);
            if (status != HAL_STATUS_OK)
            {
                break;
            }
            column += chunk;
        }
    }

    {
        hal_status_t end_status = lcd_end_write(&display->lcd);

        if (status == HAL_STATUS_OK)
        {
            status = end_status;
        }
    }
    return status;
}

static hal_status_t display_draw_transparent_runs(display_t *display,
                                                  const image_t *image,
                                                  uint32_t stride,
                                                  uint32_t clip_x,
                                                  uint32_t clip_y,
                                                  uint32_t clip_width,
                                                  uint32_t clip_height,
                                                  uint32_t dst_width,
                                                  uint32_t dst_height,
                                                  uint32_t dst_x_offset,
                                                  uint32_t dst_y_offset)
{
    uint16_t stage[DISPLAY_STAGE_PIXELS];
    uint32_t row;

    for (row = 0U; row < clip_height; row++)
    {
        uint32_t source_y =
            (uint32_t)(((uint64_t)(dst_y_offset + row) * image->height) / dst_height);
        uint32_t column = 0U;

        while (column < clip_width)
        {
            uint32_t run_start;
            uint32_t run_length;
            uint32_t offset;
            hal_status_t status;

            while (column < clip_width)
            {
                uint32_t source_x = (uint32_t)(((uint64_t)(dst_x_offset + column) *
                                                image->width) /
                                               dst_width);
                uint16_t color = display_decode_pixel(image, stride, source_x, source_y);

                if (color != image->transparent_color)
                {
                    break;
                }
                column++;
            }
            if (column >= clip_width)
            {
                break;
            }

            run_start = column;
            while (column < clip_width)
            {
                uint32_t source_x = (uint32_t)(((uint64_t)(dst_x_offset + column) *
                                                image->width) /
                                               dst_width);
                uint16_t color = display_decode_pixel(image, stride, source_x, source_y);

                if (color == image->transparent_color)
                {
                    break;
                }
                column++;
            }
            run_length = column - run_start;

            status = lcd_begin_write(&display->lcd, (uint16_t)(clip_x + run_start),
                                     (uint16_t)(clip_y + row), (uint16_t)run_length, 1U);
            if (status != HAL_STATUS_OK)
            {
                return status;
            }

            for (offset = 0U; offset < run_length; offset += DISPLAY_STAGE_PIXELS)
            {
                uint32_t chunk = run_length - offset;

                if (chunk > DISPLAY_STAGE_PIXELS)
                {
                    chunk = DISPLAY_STAGE_PIXELS;
                }

                display_fill_stage(image, stride, source_y, dst_width,
                                   dst_x_offset + run_start + offset, chunk, 0U, 0U, stage);
                status = lcd_write_rgb565(&display->lcd, stage, chunk);
                if (status != HAL_STATUS_OK)
                {
                    break;
                }
            }

            {
                hal_status_t end_status = lcd_end_write(&display->lcd);

                if (status == HAL_STATUS_OK)
                {
                    status = end_status;
                }
            }
            if (status != HAL_STATUS_OK)
            {
                return status;
            }
        }
    }

    return HAL_STATUS_OK;
}

hal_status_t display_init(display_t *display, const display_config_t *config)
{
    hal_status_t status;

    if (display == NULL || config == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    memset(display, 0, sizeof(*display));
    status = lcd_init(&display->lcd, &config->lcd);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    display->width = config->lcd.width;
    display->height = config->lcd.height;
    display->initialized = 1U;
    return HAL_STATUS_OK;
}

hal_status_t display_deinit(display_t *display)
{
    hal_status_t status;

    if (display == NULL || display->initialized == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    status = lcd_deinit(&display->lcd);
    display->initialized = 0U;
    return status;
}

hal_status_t display_get_info(const display_t *display, display_info_t *info)
{
    if (display == NULL || display->initialized == 0U || info == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    info->width = display->width;
    info->height = display->height;
    info->controller = display->lcd.config.controller;
    (void)memcpy(info->controller_id, display->lcd.controller_id,
                 sizeof(info->controller_id));
    info->controller_id_valid = display->lcd.controller_id_valid;
    return HAL_STATUS_OK;
}

const char *display_controller_name(lcd_controller_t controller)
{
    switch (controller)
    {
        case LCD_CONTROLLER_AUTO:
            return "AUTO";
        case LCD_CONTROLLER_ST7789V:
            return "ST7789V";
        case LCD_CONTROLLER_ILI9341:
            return "ILI9341";
        case LCD_CONTROLLER_CUSTOM:
            return "CUSTOM";
        default:
            return "UNKNOWN";
    }
}

hal_status_t display_clear(display_t *display, uint16_t color)
{
    if (display == NULL || display->initialized == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    return lcd_fill_screen(&display->lcd, color);
}

hal_status_t display_fill_rect(display_t *display,
                               int32_t x,
                               int32_t y,
                               int32_t width,
                               int32_t height,
                               uint16_t color)
{
    int64_t x0;
    int64_t y0;
    int64_t x1;
    int64_t y1;

    if (display == NULL || display->initialized == 0U || width <= 0 || height <= 0)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    x0 = (x < 0) ? 0 : x;
    y0 = (y < 0) ? 0 : y;
    x1 = (int64_t)x + width;
    y1 = (int64_t)y + height;
    if (x1 > display->width)
    {
        x1 = display->width;
    }
    if (y1 > display->height)
    {
        y1 = display->height;
    }
    if (x0 >= x1 || y0 >= y1)
    {
        return HAL_STATUS_OK;
    }

    return lcd_fill_rect(&display->lcd, (uint16_t)x0, (uint16_t)y0,
                         (uint16_t)(x1 - x0), (uint16_t)(y1 - y0), color);
}

hal_status_t display_draw_image(display_t *display,
                                const image_t *image,
                                int32_t x,
                                int32_t y)
{
    display_draw_options_t options = {
        .x = x,
        .y = y,
        .fit = DISPLAY_FIT_NONE,
        .has_background = 0U,
        .background_color = LCD_COLOR_BLACK
    };

    return display_draw_image_ex(display, image, &options);
}

hal_status_t display_draw_image_ex(display_t *display,
                                   const image_t *image,
                                   const display_draw_options_t *options)
{
    display_draw_options_t local_options;
    uint32_t stride;
    int32_t dst_x;
    int32_t dst_y;
    int32_t dst_width;
    int32_t dst_height;
    int64_t raw_x0;
    int64_t raw_y0;
    int64_t raw_x1;
    int64_t raw_y1;
    int64_t clip_x0;
    int64_t clip_y0;
    int64_t clip_x1;
    int64_t clip_y1;
    uint32_t dst_x_offset;
    uint32_t dst_y_offset;
    uint8_t composite_background;
    hal_status_t status;

    if (display == NULL || display->initialized == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }
    status = display_validate_image(image, &stride);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    if (options == NULL)
    {
        local_options.x = 0;
        local_options.y = 0;
        local_options.fit = DISPLAY_FIT_NONE;
        local_options.has_background = 0U;
        local_options.background_color = LCD_COLOR_BLACK;
    }
    else
    {
        local_options = *options;
    }

    status = display_layout_image(display, image, local_options.fit, local_options.x,
                                  local_options.y, &dst_x, &dst_y, &dst_width, &dst_height);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    raw_x0 = dst_x;
    raw_y0 = dst_y;
    raw_x1 = (int64_t)dst_x + dst_width;
    raw_y1 = (int64_t)dst_y + dst_height;
    clip_x0 = (raw_x0 < 0) ? 0 : raw_x0;
    clip_y0 = (raw_y0 < 0) ? 0 : raw_y0;
    clip_x1 = (raw_x1 > display->width) ? display->width : raw_x1;
    clip_y1 = (raw_y1 > display->height) ? display->height : raw_y1;
    if (clip_x0 >= clip_x1 || clip_y0 >= clip_y1)
    {
        return HAL_STATUS_OK;
    }

    dst_x_offset = (uint32_t)(clip_x0 - raw_x0);
    dst_y_offset = (uint32_t)(clip_y0 - raw_y0);
    composite_background =
        (image->has_transparent_color != 0U && local_options.has_background != 0U) ? 1U : 0U;

    if (image->has_transparent_color != 0U && composite_background == 0U)
    {
        return display_draw_transparent_runs(
            display, image, stride, (uint32_t)clip_x0, (uint32_t)clip_y0,
            (uint32_t)(clip_x1 - clip_x0), (uint32_t)(clip_y1 - clip_y0),
            (uint32_t)dst_width, (uint32_t)dst_height, dst_x_offset, dst_y_offset);
    }

    return display_draw_full_rect(
        display, image, stride, (uint32_t)clip_x0, (uint32_t)clip_y0,
        (uint32_t)(clip_x1 - clip_x0), (uint32_t)(clip_y1 - clip_y0),
        (uint32_t)dst_width, (uint32_t)dst_height, dst_x_offset, dst_y_offset,
        composite_background, local_options.background_color);
}
