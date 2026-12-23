#include "service_display.h"

#include "board.h"
#include "display.h"
#include "log.h"
#include "service_display_config.h"

#include <stddef.h>
#include <string.h>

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

#define SERVICE_DISPLAY_EYE_LEFT  0U
#define SERVICE_DISPLAY_EYE_RIGHT 1U
#define SERVICE_DISPLAY_EYE_COUNT 2U
#define SERVICE_DISPLAY_RANDOM_SEED 0xE11A9B5DU

typedef struct
{
    int32_t drift_x;
    int32_t drift_y;
    uint32_t next_drift_ms;
    uint32_t next_blink_ms;
    uint32_t blink_started_ms;
    uint32_t blink_duration_ms;
    uint32_t last_blink_started_ms;
    uint8_t blinking;
    uint8_t has_blinked;
    int32_t drawn_center_x;
    int32_t drawn_center_y;
    int32_t drawn_radius_x;
    int32_t drawn_radius_y;
    int32_t drawn_glow_width;
    uint8_t has_drawn;
} service_display_eye_state_t;

typedef struct
{
    int32_t short_side;
    int32_t center_x;
    int32_t center_y;
    int32_t face_radius;
    int32_t face_glow_width;
    int32_t eye_radius_x;
    int32_t eye_radius_y;
    int32_t eye_glow_width;
    int32_t eye_base_x[SERVICE_DISPLAY_EYE_COUNT];
    int32_t eye_base_y[SERVICE_DISPLAY_EYE_COUNT];
    int32_t drift_limit_x;
    int32_t drift_limit_y;
} service_display_layout_t;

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
static service_display_eye_state_t s_eyes[SERVICE_DISPLAY_EYE_COUNT];
static service_display_layout_t s_layout;
static uint32_t s_random_state;
static uint8_t s_initialized;
static uint8_t s_timing_started;

static uint8_t service_display_time_reached(uint32_t now, uint32_t deadline)
{
    return ((int32_t)(now - deadline) >= 0) ? 1U : 0U;
}

static uint32_t service_display_time_distance(uint32_t first, uint32_t second)
{
    uint32_t difference = first - second;

    return ((int32_t)difference < 0) ? (0U - difference) : difference;
}

static uint32_t service_display_random_u32(void)
{
    uint32_t value = s_random_state;

    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;
    s_random_state = value;
    return value;
}

static uint32_t service_display_random_range(uint32_t minimum, uint32_t maximum)
{
    if (maximum <= minimum)
    {
        return minimum;
    }
    return minimum + (service_display_random_u32() % (maximum - minimum + 1U));
}

static int32_t service_display_random_signed(int32_t limit)
{
    uint32_t span;

    if (limit <= 0)
    {
        return 0;
    }

    span = (uint32_t)(limit * 2 + 1);
    return (int32_t)(service_display_random_u32() % span) - limit;
}

static int32_t service_display_scale(int32_t reference, uint8_t keep_minimum)
{
    int64_t scaled = ((int64_t)reference * s_layout.short_side +
                      (SERVICE_DISPLAY_REFERENCE_SIZE / 2)) /
                     SERVICE_DISPLAY_REFERENCE_SIZE;

    if (scaled < 0)
    {
        scaled = 0;
    }
    if ((keep_minimum != 0U) && (scaled < 1))
    {
        scaled = 1;
    }
    return (int32_t)scaled;
}

static int32_t service_display_abs_i32(int32_t value)
{
    return (value < 0) ? -value : value;
}

static void service_display_update_layout(uint16_t width, uint16_t height)
{
    int32_t short_side;
    int32_t half_short;
    int32_t safe_drift;

    short_side = (width < height) ? (int32_t)width : (int32_t)height;
    half_short = short_side / 2;
    s_layout.short_side = short_side;
    s_layout.center_x = (int32_t)width / 2;
    s_layout.center_y = (int32_t)height / 2;

    s_layout.face_radius = service_display_scale(SERVICE_DISPLAY_FACE_RADIUS_REF, 1U);
    if (s_layout.face_radius > half_short)
    {
        s_layout.face_radius = half_short;
    }
    s_layout.face_glow_width = service_display_scale(SERVICE_DISPLAY_FACE_GLOW_WIDTH_REF, 0U);
    if (s_layout.face_radius + s_layout.face_glow_width > half_short)
    {
        s_layout.face_glow_width = half_short - s_layout.face_radius;
    }

    s_layout.eye_radius_x = service_display_scale(SERVICE_DISPLAY_EYE_RADIUS_X_REF, 1U);
    s_layout.eye_radius_y = service_display_scale(SERVICE_DISPLAY_EYE_RADIUS_Y_REF, 1U);
    s_layout.eye_glow_width = service_display_scale(SERVICE_DISPLAY_EYE_GLOW_WIDTH_REF, 1U);
    s_layout.eye_base_x[SERVICE_DISPLAY_EYE_LEFT] = s_layout.center_x -
        service_display_scale(SERVICE_DISPLAY_EYE_OFFSET_X_REF, 1U);
    s_layout.eye_base_x[SERVICE_DISPLAY_EYE_RIGHT] = s_layout.center_x +
        service_display_scale(SERVICE_DISPLAY_EYE_OFFSET_X_REF, 1U);
    s_layout.eye_base_y[SERVICE_DISPLAY_EYE_LEFT] = s_layout.center_y +
        service_display_scale(SERVICE_DISPLAY_EYE_OFFSET_Y_REF, 0U);
    s_layout.eye_base_y[SERVICE_DISPLAY_EYE_RIGHT] = s_layout.eye_base_y[SERVICE_DISPLAY_EYE_LEFT];

    s_layout.drift_limit_x = service_display_scale(SERVICE_DISPLAY_DRIFT_X_REF, 0U);
    safe_drift = service_display_scale(SERVICE_DISPLAY_EYE_OFFSET_X_REF, 1U) -
                 s_layout.eye_radius_x - s_layout.eye_glow_width - 1;
    if (safe_drift > s_layout.face_radius -
                     service_display_scale(SERVICE_DISPLAY_EYE_OFFSET_X_REF, 1U) -
                     s_layout.eye_radius_x - s_layout.eye_glow_width - 1)
    {
        safe_drift = s_layout.face_radius -
                     service_display_scale(SERVICE_DISPLAY_EYE_OFFSET_X_REF, 1U) -
                     s_layout.eye_radius_x - s_layout.eye_glow_width - 1;
    }
    if (safe_drift < 0)
    {
        safe_drift = 0;
    }
    if (s_layout.drift_limit_x > safe_drift)
    {
        s_layout.drift_limit_x = safe_drift;
    }

    s_layout.drift_limit_y = service_display_scale(SERVICE_DISPLAY_DRIFT_Y_REF, 0U);
    safe_drift = s_layout.face_radius -
                 service_display_abs_i32(service_display_scale(SERVICE_DISPLAY_EYE_OFFSET_Y_REF, 0U)) -
                 s_layout.eye_radius_y - s_layout.eye_glow_width - 1;
    if (safe_drift < 0)
    {
        safe_drift = 0;
    }
    if (s_layout.drift_limit_y > safe_drift)
    {
        s_layout.drift_limit_y = safe_drift;
    }
}

static hal_status_t service_display_draw_face(void)
{
    int32_t outer_radius = s_layout.face_radius + s_layout.face_glow_width;
    int32_t rim_radius = s_layout.face_radius + ((s_layout.face_glow_width + 1) / 2);
    hal_status_t status;

    status = display_clear(&s_display, SERVICE_DISPLAY_BACKGROUND_COLOR);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    status = display_fill_circle(&s_display, s_layout.center_x, s_layout.center_y,
                                 outer_radius, SERVICE_DISPLAY_FACE_OUTER_COLOR);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    status = display_fill_circle(&s_display, s_layout.center_x, s_layout.center_y,
                                 rim_radius, SERVICE_DISPLAY_FACE_RIM_COLOR);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    return display_fill_circle(&s_display, s_layout.center_x, s_layout.center_y,
                               s_layout.face_radius, SERVICE_DISPLAY_FACE_COLOR);
}

static hal_status_t service_display_draw_eye(uint32_t index, uint32_t opening_permille)
{
    service_display_eye_state_t *eye = &s_eyes[index];
    display_glow_ellipse_t ellipse;
    int32_t radius_y;
    int32_t glow_width;
    hal_status_t status;

    if (opening_permille > 1000U)
    {
        opening_permille = 1000U;
    }

    radius_y = (int32_t)(((int64_t)s_layout.eye_radius_y * (int32_t)opening_permille + 500) / 1000);
    if (radius_y < 1)
    {
        radius_y = 1;
    }
    glow_width = (int32_t)(((int64_t)s_layout.eye_glow_width * (int32_t)opening_permille + 500) / 1000);
    if ((s_layout.eye_glow_width > 0) && (glow_width < 1))
    {
        glow_width = 1;
    }

    ellipse.center_x = s_layout.eye_base_x[index] + eye->drift_x;
    ellipse.center_y = s_layout.eye_base_y[index] + eye->drift_y;
    ellipse.radius_x = s_layout.eye_radius_x;
    ellipse.radius_y = radius_y;
    ellipse.glow_width = glow_width;
    ellipse.core_color = SERVICE_DISPLAY_EYE_CORE_COLOR;
    ellipse.glow_color = SERVICE_DISPLAY_EYE_GLOW_COLOR;
    ellipse.background_color = SERVICE_DISPLAY_FACE_COLOR;

    if ((eye->has_drawn != 0U) &&
        (eye->drawn_center_x == ellipse.center_x) &&
        (eye->drawn_center_y == ellipse.center_y) &&
        (eye->drawn_radius_x == ellipse.radius_x) &&
        (eye->drawn_radius_y == ellipse.radius_y) &&
        (eye->drawn_glow_width == ellipse.glow_width))
    {
        return HAL_STATUS_OK;
    }

    if (eye->has_drawn != 0U)
    {
        int32_t old_width = 2 * (eye->drawn_radius_x + eye->drawn_glow_width);
        int32_t old_height = 2 * (eye->drawn_radius_y + eye->drawn_glow_width);

        status = display_fill_rect(&s_display,
                                   eye->drawn_center_x - eye->drawn_radius_x - eye->drawn_glow_width,
                                   eye->drawn_center_y - eye->drawn_radius_y - eye->drawn_glow_width,
                                   old_width,
                                   old_height,
                                   SERVICE_DISPLAY_FACE_COLOR);
        if (status != HAL_STATUS_OK)
        {
            return status;
        }
    }

    status = display_fill_glow_ellipse(&s_display, &ellipse);
    if (status == HAL_STATUS_OK)
    {
        eye->drawn_center_x = ellipse.center_x;
        eye->drawn_center_y = ellipse.center_y;
        eye->drawn_radius_x = ellipse.radius_x;
        eye->drawn_radius_y = ellipse.radius_y;
        eye->drawn_glow_width = ellipse.glow_width;
        eye->has_drawn = 1U;
    }
    return status;
}

static uint32_t service_display_smoothstep_permille(uint32_t value)
{
    uint64_t squared;

    if (value >= 1000U)
    {
        return 1000U;
    }

    squared = (uint64_t)value * value;
    return (uint32_t)((3000ULL * squared - 2ULL * squared * value) / 1000000ULL);
}

static uint32_t service_display_eye_opening(const service_display_eye_state_t *eye,
                                            uint32_t now_ms)
{
    uint32_t elapsed_ms;
    uint32_t duration_ms;
    uint32_t close_duration_ms;
    uint32_t progress;
    uint32_t eased;
    uint32_t min_open;

    if (eye->blinking == 0U)
    {
        return 1000U;
    }

    elapsed_ms = now_ms - eye->blink_started_ms;
    duration_ms = eye->blink_duration_ms;
    if (elapsed_ms >= duration_ms)
    {
        return 1000U;
    }

    min_open = SERVICE_DISPLAY_BLINK_MIN_OPEN_PERMILLE;
    if (min_open > 1000U)
    {
        min_open = 1000U;
    }

    close_duration_ms = (duration_ms * SERVICE_DISPLAY_BLINK_CLOSE_PERCENT) / 100U;
    if (close_duration_ms < 1U)
    {
        close_duration_ms = 1U;
    }
    if (close_duration_ms >= duration_ms)
    {
        close_duration_ms = duration_ms - 1U;
    }

    if (elapsed_ms < close_duration_ms)
    {
        progress = (elapsed_ms * 1000U) / close_duration_ms;
        eased = service_display_smoothstep_permille(progress);
        return 1000U - (((1000U - min_open) * eased) / 1000U);
    }

    progress = ((elapsed_ms - close_duration_ms) * 1000U) /
               (duration_ms - close_duration_ms);
    eased = service_display_smoothstep_permille(progress);
    return min_open + (((1000U - min_open) * eased) / 1000U);
}

static uint32_t service_display_blink_conflict_until(const service_display_eye_state_t *other)
{
    uint32_t until = 0U;

    if (other->has_blinked != 0U)
    {
        until = other->last_blink_started_ms + SERVICE_DISPLAY_BLINK_SEPARATION_MS;
    }
    if (other->blinking != 0U)
    {
        uint32_t other_end = other->blink_started_ms + other->blink_duration_ms;

        if (service_display_time_reached(other_end, until) != 0U)
        {
            until = other_end;
        }
    }
    return until;
}

static void service_display_schedule_next_blink(uint32_t index, uint32_t base_ms, uint32_t now_ms)
{
    service_display_eye_state_t *eye = &s_eyes[index];
    const service_display_eye_state_t *other = &s_eyes[1U - index];
    uint32_t due_ms = base_ms + service_display_random_range(SERVICE_DISPLAY_BLINK_MIN_INTERVAL_MS,
                                                              SERVICE_DISPLAY_BLINK_MAX_INTERVAL_MS);

    if (other->blinking == 0U)
    {
        if (service_display_time_distance(due_ms, other->next_blink_ms) <
            SERVICE_DISPLAY_BLINK_SEPARATION_MS)
        {
            uint32_t reference_ms = (service_display_time_reached(now_ms, other->next_blink_ms) != 0U)
                                        ? now_ms
                                        : other->next_blink_ms;

            due_ms = reference_ms + SERVICE_DISPLAY_BLINK_SEPARATION_MS +
                     service_display_random_range(0U, 250U);
        }
    }

    eye->next_blink_ms = due_ms;
}

static void service_display_update_blink(uint32_t index, uint32_t now_ms)
{
#if SERVICE_DISPLAY_EYE_BLINK_ENABLED
    service_display_eye_state_t *eye = &s_eyes[index];
    const service_display_eye_state_t *other = &s_eyes[1U - index];
    uint32_t conflict_until;

    if (eye->blinking != 0U)
    {
        if (service_display_time_reached(now_ms, eye->blink_started_ms + eye->blink_duration_ms) != 0U)
        {
            eye->blinking = 0U;
            service_display_schedule_next_blink(index, now_ms, now_ms);
        }
        return;
    }

    if (service_display_time_reached(now_ms, eye->next_blink_ms) == 0U)
    {
        return;
    }

    conflict_until = service_display_blink_conflict_until(other);
    if (service_display_time_reached(now_ms, conflict_until) == 0U)
    {
        eye->next_blink_ms = conflict_until + service_display_random_range(0U, 120U);
        return;
    }

    eye->blinking = 1U;
    eye->blink_started_ms = now_ms;
    eye->blink_duration_ms = service_display_random_range(SERVICE_DISPLAY_BLINK_MIN_DURATION_MS,
                                                           SERVICE_DISPLAY_BLINK_MAX_DURATION_MS);
    if (eye->blink_duration_ms < 2U)
    {
        eye->blink_duration_ms = 2U;
    }
    eye->last_blink_started_ms = now_ms;
    eye->has_blinked = 1U;
#else
    (void)index;
    (void)now_ms;
#endif
}

static void service_display_update_drift(uint32_t index, uint32_t now_ms)
{
#if SERVICE_DISPLAY_EYE_DRIFT_ENABLED
    service_display_eye_state_t *eye = &s_eyes[index];

    if ((eye->blinking != 0U) ||
        (service_display_time_reached(now_ms, eye->next_drift_ms) == 0U))
    {
        return;
    }

    eye->drift_x = service_display_random_signed(s_layout.drift_limit_x);
    eye->drift_y = service_display_random_signed(s_layout.drift_limit_y);
    eye->next_drift_ms = now_ms + service_display_random_range(SERVICE_DISPLAY_DRIFT_MIN_INTERVAL_MS,
                                                               SERVICE_DISPLAY_DRIFT_MAX_INTERVAL_MS);
#else
    (void)index;
    (void)now_ms;
#endif
}

static void service_display_start_timing(uint32_t now_ms)
{
    uint32_t index;

    for (index = 0U; index < SERVICE_DISPLAY_EYE_COUNT; index++)
    {
        service_display_eye_state_t *eye = &s_eyes[index];

        eye->blinking = 0U;
        eye->has_blinked = 0U;
        eye->next_blink_ms = now_ms + service_display_random_range(SERVICE_DISPLAY_BLINK_MIN_INTERVAL_MS,
                                                                    SERVICE_DISPLAY_BLINK_MAX_INTERVAL_MS);
        eye->next_drift_ms = now_ms + service_display_random_range(SERVICE_DISPLAY_DRIFT_MIN_INTERVAL_MS,
                                                                    SERVICE_DISPLAY_DRIFT_MAX_INTERVAL_MS);
    }

    if (service_display_time_distance(s_eyes[SERVICE_DISPLAY_EYE_LEFT].next_blink_ms,
                                      s_eyes[SERVICE_DISPLAY_EYE_RIGHT].next_blink_ms) <
        SERVICE_DISPLAY_BLINK_SEPARATION_MS)
    {
        s_eyes[SERVICE_DISPLAY_EYE_RIGHT].next_blink_ms =
            s_eyes[SERVICE_DISPLAY_EYE_LEFT].next_blink_ms + SERVICE_DISPLAY_BLINK_SEPARATION_MS +
            service_display_random_range(0U, 300U);
    }

    s_timing_started = 1U;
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
        (void)display_deinit(&s_display);
        return -1;
    }

    memset(s_eyes, 0, sizeof(s_eyes));
    s_random_state = SERVICE_DISPLAY_RANDOM_SEED;
    s_timing_started = 0U;
    service_display_update_layout(info.width, info.height);

    status = service_display_draw_face();
    if (status == HAL_STATUS_OK)
    {
        status = service_display_draw_eye(SERVICE_DISPLAY_EYE_LEFT, 1000U);
    }
    if (status == HAL_STATUS_OK)
    {
        status = service_display_draw_eye(SERVICE_DISPLAY_EYE_RIGHT, 1000U);
    }
    if (status != HAL_STATUS_OK)
    {
        log_error("DISPLAY: initial eye draw failed, status=%d", (int)status);
        (void)display_deinit(&s_display);
        return -1;
    }

    s_initialized = 1U;

    controller_id = ((uint32_t)info.controller_id[0] << 24) |
                    ((uint32_t)info.controller_id[1] << 16) |
                    ((uint32_t)info.controller_id[2] << 8) |
                    (uint32_t)info.controller_id[3];
    log_info("DISPLAY: init OK, controller=%s (%s), id=0x%08X, %ux%u, face=%dpx, eye=%dx%d, glow=%dpx",
             display_controller_name(info.controller),
             (info.controller_id_valid != 0U) ? "detected" : "default",
             (unsigned)controller_id,
             (unsigned)info.width,
             (unsigned)info.height,
             (int)s_layout.face_radius,
             (int)(s_layout.eye_radius_x * 2),
             (int)(s_layout.eye_radius_y * 2),
             (int)s_layout.eye_glow_width);
    return 0;
}

int service_display_show_eye(void)
{
    uint32_t index;
    hal_status_t status = HAL_STATUS_OK;

    if (s_initialized == 0U)
    {
        return -1;
    }

    for (index = 0U; index < SERVICE_DISPLAY_EYE_COUNT; index++)
    {
        service_display_eye_state_t *eye = &s_eyes[index];

        eye->drift_x = 0;
        eye->drift_y = 0;
        eye->blinking = 0U;
        eye->has_blinked = 0U;
        eye->next_blink_ms = 0U;
        eye->next_drift_ms = 0U;

        status = service_display_draw_eye(index, 1000U);
        if (status != HAL_STATUS_OK)
        {
            return -1;
        }
    }

    s_timing_started = 0U;
    return 0;
}

void service_display_process(uint32_t now_ms)
{
    uint32_t index;

    if (s_initialized == 0U)
    {
        return;
    }

    if (s_timing_started == 0U)
    {
        service_display_start_timing(now_ms);
        return;
    }

    for (index = 0U; index < SERVICE_DISPLAY_EYE_COUNT; index++)
    {
        service_display_update_blink(index, now_ms);
        service_display_update_drift(index, now_ms);
    }

    for (index = 0U; index < SERVICE_DISPLAY_EYE_COUNT; index++)
    {
        uint32_t opening = service_display_eye_opening(&s_eyes[index], now_ms);

        (void)service_display_draw_eye(index, opening);
    }
}
