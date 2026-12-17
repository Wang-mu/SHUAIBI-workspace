#include "service_display.h"

#include "board.h"
#include "display.h"
#include "eye_images.h"
#include "log.h"
#include "service_display_config.h"

#if BOARD_LCD_CONTROLLER == BOARD_LCD_CONTROLLER_ILI9341
#define SERVICE_DISPLAY_LCD_CONTROLLER LCD_CONTROLLER_ILI9341
#define SERVICE_DISPLAY_LCD_NAME       "ILI9341"
#elif BOARD_LCD_CONTROLLER == BOARD_LCD_CONTROLLER_ST7789V
#define SERVICE_DISPLAY_LCD_CONTROLLER LCD_CONTROLLER_ST7789V
#define SERVICE_DISPLAY_LCD_NAME       "ST7789V"
#elif BOARD_LCD_CONTROLLER == BOARD_LCD_CONTROLLER_CUSTOM
#define SERVICE_DISPLAY_LCD_CONTROLLER LCD_CONTROLLER_CUSTOM
#define SERVICE_DISPLAY_LCD_NAME       "CUSTOM"
#else
#define SERVICE_DISPLAY_LCD_CONTROLLER LCD_CONTROLLER_AUTO
#define SERVICE_DISPLAY_LCD_NAME       "AUTO"
#endif

#if BOARD_LCD_AUTO_FALLBACK == BOARD_LCD_CONTROLLER_ILI9341
#define SERVICE_DISPLAY_LCD_AUTO_FALLBACK LCD_CONTROLLER_ILI9341
#elif BOARD_LCD_AUTO_FALLBACK == BOARD_LCD_CONTROLLER_ST7789V
#define SERVICE_DISPLAY_LCD_AUTO_FALLBACK LCD_CONTROLLER_ST7789V
#elif BOARD_LCD_AUTO_FALLBACK == BOARD_LCD_CONTROLLER_CUSTOM
#define SERVICE_DISPLAY_LCD_AUTO_FALLBACK LCD_CONTROLLER_CUSTOM
#else
#define SERVICE_DISPLAY_LCD_AUTO_FALLBACK LCD_CONTROLLER_ILI9341
#endif

static const display_config_t s_display_config =
{
    .lcd =
    {
        .controller = SERVICE_DISPLAY_LCD_CONTROLLER,
        .auto_fallback = SERVICE_DISPLAY_LCD_AUTO_FALLBACK,
        .width = BOARD_LCD_WIDTH,
        .height = BOARD_LCD_HEIGHT,
        .x_offset = BOARD_LCD_X_OFFSET,
        .y_offset = BOARD_LCD_Y_OFFSET,
        .madctl = BOARD_LCD_MADCTL,
        .invert_colors = BOARD_LCD_INVERT_COLORS,
        .custom_init = (const lcd_init_command_t *)BOARD_LCD_CUSTOM_INIT,
        .custom_init_count = BOARD_LCD_CUSTOM_INIT_COUNT,
        .spi_bus =
        {
            .id = BOARD_LCD_SPI_PORT,
            .sck = { BOARD_LCD_SPI_SCK_PORT, BOARD_LCD_SPI_SCK_PIN },
            .mosi = { BOARD_LCD_SPI_MOSI_PORT, BOARD_LCD_SPI_MOSI_PIN },
            .miso = { BOARD_LCD_SPI_MISO_PORT, BOARD_LCD_SPI_MISO_PIN },
            .miso_enabled = BOARD_LCD_SPI_MISO_ENABLED,
            .max_transfer_bytes = BOARD_LCD_SPI_MAX_TRANSFER
        },
        .spi_device =
        {
            .clock_hz = BOARD_LCD_SPI_CLOCK_HZ,
            .mode = 0U
        },
        .cs =
        {
            .gpio = { BOARD_LCD_CS_PORT, BOARD_LCD_CS_PIN },
            .active_level = BOARD_LCD_CS_ACTIVE_LEVEL
        },
        .dc = { BOARD_LCD_DC_PORT, BOARD_LCD_DC_PIN },
        .reset =
        {
            .gpio = { BOARD_LCD_RESET_PORT, BOARD_LCD_RESET_PIN },
            .active_level = BOARD_LCD_RESET_ACTIVE_LEVEL
        }
    }
};

static display_t s_display;
static uint8_t s_initialized;
static uint32_t s_logged_expression;

#if SERVICE_DISPLAY_AUTO_CYCLE
typedef struct
{
    uint8_t expression;
    uint32_t duration_ms;
} eye_animation_step_t;

static const eye_animation_step_t s_eye_animation[] =
{
    { SERVICE_DISPLAY_EYE_NORMAL, SERVICE_DISPLAY_FRAME_MS },
    { SERVICE_DISPLAY_EYE_HALF, SERVICE_DISPLAY_BLINK_HALF_MS },
    { SERVICE_DISPLAY_EYE_CLOSED, SERVICE_DISPLAY_BLINK_CLOSED_MS },
    { SERVICE_DISPLAY_EYE_HAPPY, SERVICE_DISPLAY_FRAME_MS },
    { SERVICE_DISPLAY_EYE_HALF, SERVICE_DISPLAY_BLINK_HALF_MS },
    { SERVICE_DISPLAY_EYE_CLOSED, SERVICE_DISPLAY_BLINK_CLOSED_MS },
    { SERVICE_DISPLAY_EYE_NORMAL, SERVICE_DISPLAY_FRAME_MS },
    { SERVICE_DISPLAY_EYE_HALF, SERVICE_DISPLAY_BLINK_HALF_MS },
    { SERVICE_DISPLAY_EYE_CLOSED, SERVICE_DISPLAY_BLINK_CLOSED_MS },
    { SERVICE_DISPLAY_EYE_SURPRISED, SERVICE_DISPLAY_FRAME_MS },
    { SERVICE_DISPLAY_EYE_HALF, SERVICE_DISPLAY_BLINK_HALF_MS },
    { SERVICE_DISPLAY_EYE_CLOSED, SERVICE_DISPLAY_BLINK_CLOSED_MS },
    { SERVICE_DISPLAY_EYE_NORMAL, SERVICE_DISPLAY_FRAME_MS },
    { SERVICE_DISPLAY_EYE_HALF, SERVICE_DISPLAY_BLINK_HALF_MS },
    { SERVICE_DISPLAY_EYE_CLOSED, SERVICE_DISPLAY_BLINK_CLOSED_MS },
    { SERVICE_DISPLAY_EYE_ANGRY, SERVICE_DISPLAY_FRAME_MS },
    { SERVICE_DISPLAY_EYE_HALF, SERVICE_DISPLAY_BLINK_HALF_MS },
    { SERVICE_DISPLAY_EYE_CLOSED, SERVICE_DISPLAY_BLINK_CLOSED_MS },
    { SERVICE_DISPLAY_EYE_NORMAL, SERVICE_DISPLAY_FRAME_MS },
    { SERVICE_DISPLAY_EYE_HALF, SERVICE_DISPLAY_BLINK_HALF_MS },
    { SERVICE_DISPLAY_EYE_CLOSED, SERVICE_DISPLAY_BLINK_CLOSED_MS },
    { SERVICE_DISPLAY_EYE_SLEEPY, SERVICE_DISPLAY_FRAME_MS },
    { SERVICE_DISPLAY_EYE_HALF, SERVICE_DISPLAY_BLINK_HALF_MS },
    { SERVICE_DISPLAY_EYE_CLOSED, SERVICE_DISPLAY_BLINK_CLOSED_MS },
    { SERVICE_DISPLAY_EYE_NORMAL, SERVICE_DISPLAY_FRAME_MS },
    { SERVICE_DISPLAY_EYE_HALF, SERVICE_DISPLAY_BLINK_HALF_MS },
    { SERVICE_DISPLAY_EYE_CLOSED, SERVICE_DISPLAY_BLINK_CLOSED_MS },
    { SERVICE_DISPLAY_EYE_HEART, SERVICE_DISPLAY_FRAME_MS },
    { SERVICE_DISPLAY_EYE_HALF, SERVICE_DISPLAY_BLINK_HALF_MS },
    { SERVICE_DISPLAY_EYE_CLOSED, SERVICE_DISPLAY_BLINK_CLOSED_MS }
};

#define SERVICE_DISPLAY_ANIMATION_COUNT \
    ((uint32_t)(sizeof(s_eye_animation) / sizeof(s_eye_animation[0])))

static uint32_t s_animation_index;
static uint32_t s_frame_started_ms;
static uint8_t s_cycle_timer_reset;
#endif

static void log_eye_expression_change(uint32_t index)
{
    if ((index == s_logged_expression) ||
        (index == (uint32_t)SERVICE_DISPLAY_EYE_HALF) ||
        (index == (uint32_t)SERVICE_DISPLAY_EYE_CLOSED))
    {
        return;
    }

    s_logged_expression = index;
    log_info("DISPLAY: eye shown, expression=%s (%u/%u), image=%ux%u",
             g_eye_images[index].name,
             (unsigned)(index + 1U),
             (unsigned)g_eye_image_count,
             (unsigned)EYE_IMAGE_WIDTH,
             (unsigned)EYE_IMAGE_HEIGHT);
}

static int draw_eye_expression(uint32_t index)
{
    image_t image;
    display_draw_options_t options =
    {
        .x = 0,
        .y = 0,
        .fit = SERVICE_DISPLAY_EYE_FIT,
        .has_background = 0U,
        .background_color = SERVICE_DISPLAY_BACKGROUND_COLOR
    };
    hal_status_t status;

    if (s_initialized == 0U)
    {
        return -1;
    }

    if ((index >= g_eye_image_count) || (index >= (uint32_t)SERVICE_DISPLAY_EYE_COUNT))
    {
        log_error("DISPLAY: invalid eye expression index=%u", (unsigned)index);
        return -1;
    }

    image.pixels = g_eye_images[index].pixels;
    image.width = EYE_IMAGE_WIDTH;
    image.height = EYE_IMAGE_HEIGHT;
    image.stride = 0U;
    image.format = IMAGE_FORMAT_RGB565;
    image.transparent_color = 0U;
    image.has_transparent_color = 0U;

    status = display_draw_image_ex(&s_display, &image, &options);
    if (status != HAL_STATUS_OK)
    {
        log_error("DISPLAY: draw eye failed, status=%d", (int)status);
        return -1;
    }

    log_eye_expression_change(index);
    return 0;
}

int service_display_init(void)
{
    display_info_t info;
    uint32_t controller_id;
    hal_status_t status;

    if (s_initialized != 0U)
    {
        return 0;
    }

    status = display_init(&s_display, &s_display_config);
    if (status != HAL_STATUS_OK)
    {
        log_error("DISPLAY: init failed (controller=%s, sck=%u, mosi=%u, cs=%u, dc=%u, rst=%u, status=%d)",
                  SERVICE_DISPLAY_LCD_NAME,
                  (unsigned)BOARD_LCD_SPI_SCK_PIN,
                  (unsigned)BOARD_LCD_SPI_MOSI_PIN,
                  (unsigned)BOARD_LCD_CS_PIN,
                  (unsigned)BOARD_LCD_DC_PIN,
                  (unsigned)BOARD_LCD_RESET_PIN,
                  (int)status);
        return -1;
    }

    status = display_get_info(&s_display, &info);
    if (status != HAL_STATUS_OK)
    {
        log_error("DISPLAY: get info failed, status=%d", (int)status);
        return -1;
    }

    controller_id = ((uint32_t)info.controller_id[0] << 24) |
                    ((uint32_t)info.controller_id[1] << 16) |
                    ((uint32_t)info.controller_id[2] << 8) |
                    (uint32_t)info.controller_id[3];

    log_info("DISPLAY: init OK, controller=%s (%s), id=0x%08X, %ux%u",
             display_controller_name(info.controller),
             (info.controller_id_valid != 0U) ? "detected" : "default",
             (unsigned)controller_id,
             (unsigned)info.width,
             (unsigned)info.height);

    status = display_clear(&s_display, SERVICE_DISPLAY_BACKGROUND_COLOR);
    if (status != HAL_STATUS_OK)
    {
        log_error("DISPLAY: clear failed, status=%d", (int)status);
        return -1;
    }

    s_logged_expression = 0xFFFFFFFFU;
    s_initialized = 1U;
    if (service_display_show_eye() != 0)
    {
        s_initialized = 0U;
        return -1;
    }

    return 0;
}

int service_display_show_eye(void)
{
    return service_display_show_eye_expression(SERVICE_DISPLAY_EYE_NORMAL);
}

int service_display_show_eye_expression(service_display_eye_t expression)
{
    uint32_t index = (uint32_t)expression;
#if SERVICE_DISPLAY_AUTO_CYCLE
    uint32_t frame_index;
#endif

    if (draw_eye_expression(index) != 0)
    {
        return -1;
    }

#if SERVICE_DISPLAY_AUTO_CYCLE
    for (frame_index = 0U; frame_index < SERVICE_DISPLAY_ANIMATION_COUNT; frame_index++)
    {
        if (s_eye_animation[frame_index].expression == (uint8_t)index)
        {
            s_animation_index = frame_index;
            break;
        }
    }
    s_cycle_timer_reset = 1U;
#endif
    return 0;
}

void service_display_process(uint32_t now_ms)
{
    if (s_initialized == 0U)
    {
        return;
    }

#if SERVICE_DISPLAY_AUTO_CYCLE
    if (s_cycle_timer_reset != 0U)
    {
        s_frame_started_ms = now_ms;
        s_cycle_timer_reset = 0U;
        return;
    }

    if ((uint32_t)(now_ms - s_frame_started_ms) >=
        s_eye_animation[s_animation_index].duration_ms)
    {
        uint32_t next_index = s_animation_index + 1U;

        if (next_index >= SERVICE_DISPLAY_ANIMATION_COUNT)
        {
            next_index = 0U;
        }

        s_frame_started_ms = now_ms;
        if (draw_eye_expression(s_eye_animation[next_index].expression) == 0)
        {
            s_animation_index = next_index;
        }
    }
#else
    (void)now_ms;
#endif
}

uint32_t service_display_eye_count(void)
{
    return g_eye_image_count;
}

const char *service_display_eye_name(service_display_eye_t expression)
{
    uint32_t index = (uint32_t)expression;

    if ((index >= g_eye_image_count) || (index >= (uint32_t)SERVICE_DISPLAY_EYE_COUNT))
    {
        return "unknown";
    }
    return g_eye_images[index].name;
}
