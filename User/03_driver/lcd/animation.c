#include "animation.h"

#include <stddef.h>
#include <string.h>

static uint8_t animation_fit_is_valid(display_fit_t fit)
{
    switch (fit)
    {
        case DISPLAY_FIT_NONE:
        case DISPLAY_FIT_CONTAIN:
        case DISPLAY_FIT_COVER:
        case DISPLAY_FIT_STRETCH:
            return 1U;
        default:
            return 0U;
    }
}

hal_status_t animation_player_init(animation_player_t *player,
                                   const animation_player_config_t *config)
{
    uint32_t index;

    if (player == NULL || config == NULL || config->display == NULL ||
        config->display->initialized == 0U || config->frames == NULL ||
        config->frame_count == 0U || animation_fit_is_valid(config->fit) == 0U ||
        config->loop > 1U || config->clear_before_draw > 1U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    for (index = 0U; index < config->frame_count; index++)
    {
        const image_t *image = &config->frames[index].image;

        if (image->pixels == NULL || image->width == 0U || image->height == 0U ||
            config->frames[index].duration_ms == 0U)
        {
            return HAL_STATUS_INVALID_ARGUMENT;
        }
    }

    memset(player, 0, sizeof(*player));
    player->display = config->display;
    player->frames = config->frames;
    player->frame_count = config->frame_count;
    player->fit = config->fit;
    player->loop = config->loop;
    player->clear_before_draw = config->clear_before_draw;
    player->background_color = config->background_color;
    player->initialized = 1U;
    return HAL_STATUS_OK;
}

hal_status_t animation_player_show_frame(animation_player_t *player,
                                         uint32_t frame_index,
                                         uint32_t now_ms)
{
    const animation_frame_t *frame;
    display_draw_options_t options;
    hal_status_t status;

    if (player == NULL || player->initialized == 0U ||
        frame_index >= player->frame_count)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    if (player->clear_before_draw != 0U)
    {
        status = display_clear(player->display, player->background_color);
        if (status != HAL_STATUS_OK)
        {
            return status;
        }
    }

    frame = &player->frames[frame_index];
    options.x = frame->x;
    options.y = frame->y;
    options.fit = player->fit;
    options.has_background = 1U;
    options.background_color = player->background_color;

    status = display_draw_image_ex(player->display, &frame->image, &options);
    if (status == HAL_STATUS_OK)
    {
        player->current_frame = frame_index;
        player->frame_started_ms = now_ms;
    }
    return status;
}

hal_status_t animation_player_start(animation_player_t *player,
                                    uint32_t frame_index,
                                    uint32_t now_ms)
{
    hal_status_t status;

    if (player == NULL || player->initialized == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    player->playing = 0U;
    status = animation_player_show_frame(player, frame_index, now_ms);
    if (status == HAL_STATUS_OK)
    {
        player->playing = 1U;
    }
    return status;
}

hal_status_t animation_player_process(animation_player_t *player, uint32_t now_ms)
{
    const animation_frame_t *frame;
    uint32_t next_frame;

    if (player == NULL || player->initialized == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }
    if (player->playing == 0U)
    {
        return HAL_STATUS_OK;
    }

    frame = &player->frames[player->current_frame];
    if ((uint32_t)(now_ms - player->frame_started_ms) < frame->duration_ms)
    {
        return HAL_STATUS_OK;
    }

    next_frame = player->current_frame + 1U;
    if (next_frame >= player->frame_count)
    {
        if (player->loop == 0U)
        {
            player->playing = 0U;
            return HAL_STATUS_OK;
        }
        next_frame = 0U;
    }

    return animation_player_show_frame(player, next_frame, now_ms);
}

void animation_player_pause(animation_player_t *player)
{
    if (player != NULL)
    {
        player->playing = 0U;
    }
}

hal_status_t animation_player_resume(animation_player_t *player, uint32_t now_ms)
{
    if (player == NULL || player->initialized == 0U)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    player->frame_started_ms = now_ms;
    player->playing = 1U;
    return HAL_STATUS_OK;
}

void animation_player_stop(animation_player_t *player)
{
    if (player == NULL)
    {
        return;
    }

    player->playing = 0U;
    player->current_frame = 0U;
    player->frame_started_ms = 0U;
}

uint8_t animation_player_is_playing(const animation_player_t *player)
{
    if (player == NULL || player->initialized == 0U)
    {
        return 0U;
    }
    return player->playing;
}
