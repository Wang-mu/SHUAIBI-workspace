#include "lcd.h"
#include "hal_system.h"
#include <stddef.h>
#include <string.h>

/* 通用 MIPI-DBI 风格命令 */
#define LCD_CMD_SWRESET        0x01U
#define LCD_CMD_SLPIN          0x10U
#define LCD_CMD_SLPOUT         0x11U
#define LCD_CMD_INVOFF         0x20U
#define LCD_CMD_INVON          0x21U
#define LCD_CMD_DISPOFF        0x28U
#define LCD_CMD_DISPON         0x29U
#define LCD_CMD_CASET          0x2AU
#define LCD_CMD_RASET          0x2BU
#define LCD_CMD_RAMWR          0x2CU
#define LCD_CMD_MADCTL         0x36U
#define LCD_CMD_RDID4          0xD3U

#define LCD_PIXEL_BUFFER_BYTES 256U
#define LCD_RESET_PULSE_MS     20U
#define LCD_RESET_WAIT_MS      120U
#define LCD_DISPLAY_WAIT_MS    20U

static const lcd_init_command_t s_st7789_init[] =
{
    { 0x01U, 0U, { 0U }, 150U },                                               /* SWRESET */
    { 0x11U, 0U, { 0U }, 120U },                                               /* SLPOUT */
    { 0x3AU, 1U, { 0x55U }, 0U },                                              /* COLMOD 16bit */
    { 0xB2U, 5U, { 0x0CU, 0x0CU, 0x00U, 0x33U, 0x33U }, 0U },                  /* PORCTRL */
    { 0xB7U, 1U, { 0x35U }, 0U },                                              /* GCTRL */
    { 0xBBU, 1U, { 0x19U }, 0U },                                              /* VCOMS */
    { 0xC0U, 1U, { 0x2CU }, 0U },                                              /* LCMCTRL */
    { 0xC2U, 1U, { 0x01U }, 0U },                                              /* VDVVRHEN */
    { 0xC3U, 1U, { 0x12U }, 0U },                                              /* VRHS */
    { 0xC4U, 1U, { 0x20U }, 0U },                                              /* VDVS */
    { 0xC6U, 1U, { 0x0FU }, 0U },                                              /* FRCTRL2 */
    { 0xD0U, 2U, { 0xA4U, 0xA1U }, 0U },                                       /* PWCTRL1 */
    { 0xE0U, 14U, { 0xD0U, 0x04U, 0x0DU, 0x11U, 0x13U, 0x2BU, 0x3FU,
                    0x54U, 0x4CU, 0x18U, 0x0DU, 0x0BU, 0x1FU, 0x23U }, 0U }, /* PVGAMCTRL */
    { 0xE1U, 14U, { 0xD0U, 0x04U, 0x0CU, 0x11U, 0x13U, 0x2CU, 0x3FU,
                    0x44U, 0x51U, 0x2FU, 0x1FU, 0x1FU, 0x20U, 0x23U }, 0U }, /* NVGAMCTRL */
    { 0x13U, 0U, { 0U }, 0U }                                                  /* NORON */
};

static const lcd_init_command_t s_ili9341_init[] =
{
    { 0x01U, 0U, { 0U }, 150U },                                               /* SWRESET */
    { 0xCFU, 3U, { 0x00U, 0xC1U, 0x30U }, 0U },                                /* Power control B */
    { 0xEDU, 4U, { 0x64U, 0x03U, 0x12U, 0x81U }, 0U },                         /* Power on sequence */
    { 0xE8U, 3U, { 0x85U, 0x00U, 0x78U }, 0U },                                /* Driver timing A */
    { 0xCBU, 5U, { 0x39U, 0x2CU, 0x00U, 0x34U, 0x02U }, 0U },                  /* Power control A */
    { 0xF7U, 1U, { 0x20U }, 0U },                                              /* Pump ratio */
    { 0xEAU, 2U, { 0x00U, 0x00U }, 0U },                                       /* Driver timing B */
    { 0xC0U, 1U, { 0x23U }, 0U },                                              /* Power control 1 */
    { 0xC1U, 1U, { 0x10U }, 0U },                                              /* Power control 2 */
    { 0xC5U, 2U, { 0x3EU, 0x28U }, 0U },                                       /* VCOM control 1 */
    { 0xC7U, 1U, { 0x86U }, 0U },                                              /* VCOM control 2 */
    { 0x3AU, 1U, { 0x55U }, 0U },                                              /* COLMOD 16bit */
    { 0xB1U, 2U, { 0x00U, 0x18U }, 0U },                                       /* Frame rate */
    { 0xB6U, 4U, { 0x0AU, 0x82U, 0x27U, 0x00U }, 0U },                         /* Display function */
    { 0xF2U, 1U, { 0x00U }, 0U },                                              /* 3Gamma disable */
    { 0x26U, 1U, { 0x01U }, 0U },                                              /* Gamma curve */
    { 0xE0U, 15U, { 0x0FU, 0x31U, 0x2BU, 0x0CU, 0x0EU, 0x08U, 0x4EU, 0xF1U,
                    0x37U, 0x07U, 0x10U, 0x03U, 0x0EU, 0x09U, 0x00U }, 0U }, /* PVGAMCTRL */
    { 0xE1U, 15U, { 0x00U, 0x0EU, 0x14U, 0x03U, 0x11U, 0x07U, 0x31U, 0xC1U,
                    0x48U, 0x08U, 0x0FU, 0x0CU, 0x31U, 0x36U, 0x0FU }, 0U }, /* NVGAMCTRL */
    { 0xB4U, 1U, { 0x01U }, 0U },                                              /* Display inversion */
    { 0x11U, 0U, { 0U }, 120U }                                                /* SLPOUT */
};

static hal_gpio_level_t lcd_inactive_level(hal_gpio_level_t active_level)
{
    return (active_level == HAL_GPIO_LEVEL_HIGH) ? HAL_GPIO_LEVEL_LOW : HAL_GPIO_LEVEL_HIGH;
}

static hal_status_t lcd_select(lcd_t *lcd)
{
    return hal_gpio_write(&lcd->config.cs.gpio, lcd->config.cs.active_level);
}

static hal_status_t lcd_deselect(lcd_t *lcd)
{
    return hal_gpio_write(&lcd->config.cs.gpio,
                          lcd_inactive_level(lcd->config.cs.active_level));
}

static hal_status_t lcd_finish(lcd_t *lcd, hal_status_t status)
{
    hal_status_t cs_status = lcd_deselect(lcd);

    if (status != HAL_STATUS_OK)
    {
        return status;
    }
    return cs_status;
}

/* 拉低 CS、发送命令并保持 CS 有效，供后续连续写参数/像素。失败时自动释放 CS。 */
static hal_status_t lcd_start_command(lcd_t *lcd, uint8_t command)
{
    hal_status_t status;

    status = lcd_select(lcd);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    status = hal_gpio_write(&lcd->config.dc, HAL_GPIO_LEVEL_LOW);
    if (status != HAL_STATUS_OK)
    {
        return lcd_finish(lcd, status);
    }

    status = hal_spi_write(&lcd->spi, &command, 1U);
    if (status != HAL_STATUS_OK)
    {
        return lcd_finish(lcd, status);
    }

    return HAL_STATUS_OK;
}

static hal_status_t lcd_read_id4(lcd_t *lcd, uint8_t id[4])
{
    hal_status_t status;
    uint8_t command = LCD_CMD_RDID4;

    status = lcd_select(lcd);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    status = hal_gpio_write(&lcd->config.dc, HAL_GPIO_LEVEL_LOW);
    if (status == HAL_STATUS_OK)
    {
        status = hal_spi_write(&lcd->spi, &command, 1U);
    }
    if (status == HAL_STATUS_OK)
    {
        status = hal_gpio_write(&lcd->config.dc, HAL_GPIO_LEVEL_HIGH);
    }
    if (status == HAL_STATUS_OK)
    {
        status = hal_spi_read(&lcd->spi, id, 4U);
    }

    return lcd_finish(lcd, status);
}

static hal_status_t lcd_send_command(lcd_t *lcd, uint8_t command)
{
    return lcd_finish(lcd, lcd_start_command(lcd, command));
}

static hal_status_t lcd_send_command_data(lcd_t *lcd,
                                          uint8_t command,
                                          const uint8_t *data,
                                          uint32_t length)
{
    hal_status_t status = lcd_start_command(lcd, command);

    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    if (length > 0U)
    {
        status = hal_gpio_write(&lcd->config.dc, HAL_GPIO_LEVEL_HIGH);
        if (status == HAL_STATUS_OK)
        {
            status = hal_spi_write(&lcd->spi, data, length);
        }
    }

    return lcd_finish(lcd, status);
}

static hal_status_t lcd_validate_init_table(const lcd_init_command_t *table, size_t count)
{
    size_t i;

    if (table == NULL || count == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    for (i = 0U; i < count; i++)
    {
        if (table[i].length > LCD_INIT_DATA_MAX_LENGTH)
        {
            return HAL_STATUS_INVALID_ARGUMENT;
        }
    }
    return HAL_STATUS_OK;
}

static hal_status_t lcd_run_init_table(lcd_t *lcd,
                                       const lcd_init_command_t *table,
                                       size_t count)
{
    size_t i;
    hal_status_t status;

    status = lcd_validate_init_table(table, count);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    for (i = 0U; i < count; i++)
    {
        status = lcd_send_command_data(lcd, table[i].command, table[i].data, table[i].length);
        if (status != HAL_STATUS_OK)
        {
            return status;
        }
        if (table[i].delay_ms > 0U)
        {
            hal_delay_ms(table[i].delay_ms);
        }
    }

    return HAL_STATUS_OK;
}

static hal_status_t lcd_hardware_reset(lcd_t *lcd)
{
    hal_status_t status;

    status = hal_gpio_write(&lcd->config.reset.gpio, lcd->config.reset.active_level);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }
    hal_delay_ms(LCD_RESET_PULSE_MS);

    status = hal_gpio_write(&lcd->config.reset.gpio,
                            lcd_inactive_level(lcd->config.reset.active_level));
    if (status != HAL_STATUS_OK)
    {
        return status;
    }
    hal_delay_ms(LCD_RESET_WAIT_MS);
    return HAL_STATUS_OK;
}

static hal_status_t lcd_apply_config(lcd_t *lcd)
{
    uint8_t madctl = lcd->config.madctl;
    hal_status_t status;

    status = lcd_send_command_data(lcd, LCD_CMD_MADCTL, &madctl, 1U);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    status = lcd_send_command(lcd,
                              (lcd->config.invert_colors != 0U) ? LCD_CMD_INVON : LCD_CMD_INVOFF);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    status = lcd_send_command(lcd, LCD_CMD_DISPON);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    hal_delay_ms(LCD_DISPLAY_WAIT_MS);
    return HAL_STATUS_OK;
}

/* 设置列/行地址并发送 RAMWR；成功时保持 CS 有效、DC 为高，等待连续像素数据。 */
static hal_status_t lcd_set_window(lcd_t *lcd,
                                   uint16_t x,
                                   uint16_t y,
                                   uint16_t width,
                                   uint16_t height)
{
    uint32_t x_start = (uint32_t)lcd->config.x_offset + x;
    uint32_t y_start = (uint32_t)lcd->config.y_offset + y;
    uint32_t x_end = x_start + width - 1U;
    uint32_t y_end = y_start + height - 1U;
    uint8_t params[4];
    hal_status_t status;

    if (x_end > 0xFFFFU || y_end > 0xFFFFU)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    params[0] = (uint8_t)(x_start >> 8);
    params[1] = (uint8_t)(x_start & 0xFFU);
    params[2] = (uint8_t)(x_end >> 8);
    params[3] = (uint8_t)(x_end & 0xFFU);

    status = lcd_send_command_data(lcd, LCD_CMD_CASET, params, sizeof(params));
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    params[0] = (uint8_t)(y_start >> 8);
    params[1] = (uint8_t)(y_start & 0xFFU);
    params[2] = (uint8_t)(y_end >> 8);
    params[3] = (uint8_t)(y_end & 0xFFU);

    status = lcd_send_command_data(lcd, LCD_CMD_RASET, params, sizeof(params));
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    status = lcd_start_command(lcd, LCD_CMD_RAMWR);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    status = hal_gpio_write(&lcd->config.dc, HAL_GPIO_LEVEL_HIGH);
    if (status != HAL_STATUS_OK)
    {
        return lcd_finish(lcd, status);
    }

    return HAL_STATUS_OK;
}

static hal_status_t lcd_controller_from_id(const uint8_t id[4], lcd_controller_t *controller)
{
    if (id[1] == 0x93U && id[2] == 0x41U)
    {
        *controller = LCD_CONTROLLER_ILI9341;
        return HAL_STATUS_OK;
    }
    if (id[1] == 0x85U && id[2] == 0x85U)
    {
        *controller = LCD_CONTROLLER_ST7789V;
        return HAL_STATUS_OK;
    }
    return HAL_STATUS_UNSUPPORTED;
}

hal_status_t lcd_init(lcd_t *lcd, const lcd_config_t *config)
{
    lcd_config_t local_config;
    hal_status_t status;

    if (lcd == NULL || config == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    local_config = *config;

    if (local_config.controller != LCD_CONTROLLER_AUTO &&
        local_config.controller != LCD_CONTROLLER_ST7789V &&
        local_config.controller != LCD_CONTROLLER_ILI9341 &&
        local_config.controller != LCD_CONTROLLER_CUSTOM)
    {
        return HAL_STATUS_UNSUPPORTED;
    }

    if (local_config.controller == LCD_CONTROLLER_CUSTOM &&
        lcd_validate_init_table(local_config.custom_init, local_config.custom_init_count) !=
            HAL_STATUS_OK)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    if (local_config.controller == LCD_CONTROLLER_AUTO &&
        local_config.auto_fallback != LCD_CONTROLLER_ST7789V &&
        local_config.auto_fallback != LCD_CONTROLLER_ILI9341 &&
        local_config.auto_fallback != LCD_CONTROLLER_CUSTOM)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    if (local_config.controller == LCD_CONTROLLER_AUTO &&
        local_config.auto_fallback == LCD_CONTROLLER_CUSTOM &&
        lcd_validate_init_table(local_config.custom_init, local_config.custom_init_count) !=
            HAL_STATUS_OK)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    if (local_config.width == 0U || local_config.height == 0U ||
        local_config.spi_bus.max_transfer_bytes < 2U || local_config.spi_device.clock_hz == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    memset(lcd, 0, sizeof(*lcd));
    lcd->config = local_config;

    status = hal_gpio_init(&lcd->config.cs.gpio, HAL_GPIO_MODE_OUTPUT_PP);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }
    status = hal_gpio_init(&lcd->config.dc, HAL_GPIO_MODE_OUTPUT_PP);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }
    status = hal_gpio_init(&lcd->config.reset.gpio, HAL_GPIO_MODE_OUTPUT_PP);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    status = lcd_deselect(lcd);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }
    status = hal_gpio_write(&lcd->config.dc, HAL_GPIO_LEVEL_LOW);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }
    status = hal_gpio_write(&lcd->config.reset.gpio,
                            lcd_inactive_level(lcd->config.reset.active_level));
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    status = hal_spi_init(&lcd->spi, &lcd->config.spi_bus, &lcd->config.spi_device);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    status = lcd_hardware_reset(lcd);
    if (status == HAL_STATUS_OK && lcd->config.controller == LCD_CONTROLLER_AUTO)
    {
        uint8_t id[4] = { 0U };
        lcd_controller_t detected = lcd->config.auto_fallback;

        lcd->config.controller = lcd->config.auto_fallback;
        if (lcd->config.spi_bus.miso_enabled != 0U && lcd_read_id4(lcd, id) == HAL_STATUS_OK)
        {
            (void)memcpy(lcd->controller_id, id, sizeof(id));
            if (lcd_controller_from_id(id, &detected) == HAL_STATUS_OK)
            {
                lcd->config.controller = detected;
                lcd->controller_id_valid = 1U;
            }
        }
    }

    if (status == HAL_STATUS_OK)
    {
        switch (lcd->config.controller)
        {
            case LCD_CONTROLLER_ILI9341:
                status = lcd_run_init_table(lcd, s_ili9341_init,
                                            sizeof(s_ili9341_init) / sizeof(s_ili9341_init[0]));
                break;
            case LCD_CONTROLLER_ST7789V:
                status = lcd_run_init_table(lcd, s_st7789_init,
                                            sizeof(s_st7789_init) / sizeof(s_st7789_init[0]));
                break;
            case LCD_CONTROLLER_CUSTOM:
                status = lcd_run_init_table(lcd, lcd->config.custom_init,
                                            lcd->config.custom_init_count);
                break;
            default:
                status = HAL_STATUS_UNSUPPORTED;
                break;
        }
    }
    if (status == HAL_STATUS_OK)
    {
        status = lcd_apply_config(lcd);
    }

    if (status != HAL_STATUS_OK)
    {
        (void)lcd_deselect(lcd);
        (void)hal_spi_deinit(&lcd->spi);
        lcd->initialized = 0U;
        return status;
    }

    lcd->initialized = 1U;
    return HAL_STATUS_OK;
}

hal_status_t lcd_deinit(lcd_t *lcd)
{
    hal_status_t result = HAL_STATUS_OK;
    hal_status_t status;

    if (lcd == NULL || lcd->initialized == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    status = lcd_send_command(lcd, LCD_CMD_DISPOFF);
    if (status != HAL_STATUS_OK)
    {
        result = status;
    }

    status = lcd_send_command(lcd, LCD_CMD_SLPIN);
    if (status != HAL_STATUS_OK && result == HAL_STATUS_OK)
    {
        result = status;
    }

    (void)lcd_deselect(lcd);
    status = hal_spi_deinit(&lcd->spi);
    if (status != HAL_STATUS_OK && result == HAL_STATUS_OK)
    {
        result = status;
    }

    lcd->initialized = 0U;
    return result;
}

hal_status_t lcd_begin_write(lcd_t *lcd,
                             uint16_t x,
                             uint16_t y,
                             uint16_t width,
                             uint16_t height)
{
    if (lcd == NULL || lcd->initialized == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }
    if (width == 0U || height == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }
    if (x >= lcd->config.width || y >= lcd->config.height ||
        (uint32_t)width > (uint32_t)lcd->config.width - x ||
        (uint32_t)height > (uint32_t)lcd->config.height - y)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    return lcd_set_window(lcd, x, y, width, height);
}

hal_status_t lcd_write_rgb565(lcd_t *lcd, const uint16_t *pixels, uint32_t count)
{
    uint8_t pixel_bytes[LCD_PIXEL_BUFFER_BYTES];
    uint32_t max_bytes;
    uint32_t pixels_per_chunk;
    uint32_t offset = 0U;
    hal_status_t status = HAL_STATUS_OK;

    if (lcd == NULL || lcd->initialized == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }
    if (count == 0U)
    {
        return HAL_STATUS_OK;
    }
    if (pixels == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    max_bytes = lcd->config.spi_bus.max_transfer_bytes;
    if (max_bytes > sizeof(pixel_bytes))
    {
        max_bytes = sizeof(pixel_bytes);
    }
    max_bytes &= ~1U;
    if (max_bytes < 2U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }
    pixels_per_chunk = max_bytes / 2U;

    while (offset < count)
    {
        uint32_t chunk = count - offset;
        uint32_t i;

        if (chunk > pixels_per_chunk)
        {
            chunk = pixels_per_chunk;
        }

        for (i = 0U; i < chunk; i++)
        {
            uint16_t color = pixels[offset + i];

            pixel_bytes[i * 2U]      = (uint8_t)(color >> 8);
            pixel_bytes[i * 2U + 1U] = (uint8_t)(color & 0xFFU);
        }

        status = hal_spi_write(&lcd->spi, pixel_bytes, chunk * 2U);
        if (status != HAL_STATUS_OK)
        {
            break;
        }
        offset += chunk;
    }

    return status;
}

hal_status_t lcd_end_write(lcd_t *lcd)
{
    if (lcd == NULL || lcd->initialized == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    return lcd_deselect(lcd);
}

hal_status_t lcd_fill_screen(lcd_t *lcd, uint16_t color)
{
    if (lcd == NULL || lcd->initialized == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    return lcd_fill_rect(lcd, 0U, 0U, lcd->config.width, lcd->config.height, color);
}

hal_status_t lcd_fill_rect(lcd_t *lcd,
                           uint16_t x,
                           uint16_t y,
                           uint16_t width,
                           uint16_t height,
                           uint16_t color)
{
    uint8_t pixel_bytes[LCD_PIXEL_BUFFER_BYTES];
    uint32_t max_bytes;
    uint32_t pixels_per_chunk;
    uint32_t remaining_pixels;
    uint32_t index;
    hal_status_t status;

    if (lcd == NULL || lcd->initialized == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }
    if (width == 0U || height == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }
    if (x >= lcd->config.width || y >= lcd->config.height ||
        (uint32_t)width > (uint32_t)lcd->config.width - x ||
        (uint32_t)height > (uint32_t)lcd->config.height - y)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    max_bytes = lcd->config.spi_bus.max_transfer_bytes;
    if (max_bytes > sizeof(pixel_bytes))
    {
        max_bytes = sizeof(pixel_bytes);
    }
    max_bytes &= ~1U;
    if (max_bytes < 2U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }
    pixels_per_chunk = max_bytes / 2U;

    for (index = 0U; index < pixels_per_chunk; index++)
    {
        pixel_bytes[index * 2U]      = (uint8_t)(color >> 8);
        pixel_bytes[index * 2U + 1U] = (uint8_t)(color & 0xFFU);
    }

    status = lcd_begin_write(lcd, x, y, width, height);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    remaining_pixels = (uint32_t)width * (uint32_t)height;
    while (remaining_pixels > 0U)
    {
        uint32_t chunk_pixels = (remaining_pixels > pixels_per_chunk)
                                    ? pixels_per_chunk
                                    : remaining_pixels;

        status = hal_spi_write(&lcd->spi, pixel_bytes, chunk_pixels * 2U);
        if (status != HAL_STATUS_OK)
        {
            break;
        }
        remaining_pixels -= chunk_pixels;
    }

    {
        hal_status_t end_status = lcd_end_write(lcd);

        if (status == HAL_STATUS_OK)
        {
            status = end_status;
        }
    }
    return status;
}
