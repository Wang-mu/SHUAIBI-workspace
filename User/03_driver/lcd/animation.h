#ifndef ANIMATION_H
#define ANIMATION_H

#include <stdint.h>
#include "display.h"

/* ============================ 帧动画播放器 ============================
 *
 * 上层只需要准备已经解码好的图片帧、每帧显示时长和位置，不需要关心
 * 屏幕分辨率、字节序、显存窗口或控制器命令。图片帧可使用 RGB565、
 * RGB565 大端或 RGB888 格式，并支持透明色与屏幕适配。
 * ====================================================================== */

typedef struct
{
    image_t image;
    int32_t x;             /**< FIT_NONE 时的显示位置；其他适配方式下忽略 */
    int32_t y;             /**< FIT_NONE 时的显示位置；其他适配方式下忽略 */
    uint32_t duration_ms;  /**< 当前帧持续时间，必须大于 0 */
} animation_frame_t;

typedef struct
{
    display_t *display;               /**< 已初始化的显示设备，不能为 NULL */
    const animation_frame_t *frames;  /**< 帧数组，生命周期需覆盖播放过程 */
    uint32_t frame_count;             /**< 帧数量，必须大于 0 */
    display_fit_t fit;                /**< 每帧相对屏幕的适配方式 */
    uint8_t loop;                     /**< 1：循环播放；0：播放到最后一帧停止 */
    uint8_t clear_before_draw;        /**< 1：每帧绘制前先用背景色清屏 */
    uint16_t background_color;        /**< 背景色；透明像素合成和清屏时使用 */
} animation_player_config_t;

typedef struct
{
    display_t *display;
    const animation_frame_t *frames;
    uint32_t frame_count;
    display_fit_t fit;
    uint8_t loop;
    uint8_t clear_before_draw;
    uint16_t background_color;
    uint32_t current_frame;
    uint32_t frame_started_ms;
    uint8_t playing;
    uint8_t initialized;
} animation_player_t;

/**
 * @brief 初始化动画播放器，不立即绘制。
 * @param player 播放器句柄，不能为 NULL。
 * @param config 播放配置，不能为 NULL。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t animation_player_init(animation_player_t *player,
                                   const animation_player_config_t *config);

/**
 * @brief 从指定帧开始播放，并立即绘制该帧。
 * @param player 已初始化的播放器。
 * @param frame_index 起始帧索引。
 * @param now_ms 当前毫秒时间。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t animation_player_start(animation_player_t *player,
                                    uint32_t frame_index,
                                    uint32_t now_ms);

/**
 * @brief 周期处理动画帧切换；需在主循环中重复调用。
 * @param player 已初始化的播放器。
 * @param now_ms 当前毫秒时间，需与 start/resume 使用同一时基。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t animation_player_process(animation_player_t *player, uint32_t now_ms);

/**
 * @brief 立即显示指定帧并重置该帧计时，不改变当前播放/暂停状态。
 * @param player 已初始化的播放器。
 * @param frame_index 要显示的帧索引。
 * @param now_ms 当前毫秒时间。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t animation_player_show_frame(animation_player_t *player,
                                         uint32_t frame_index,
                                         uint32_t now_ms);

/**
 * @brief 暂停播放，保留当前画面和帧索引。
 * @param player 播放器句柄，可为 NULL。
 */
void animation_player_pause(animation_player_t *player);

/**
 * @brief 从当前帧恢复播放，并重新计算当前帧持续时间。
 * @param player 已初始化的播放器。
 * @param now_ms 当前毫秒时间。
 * @return HAL_STATUS_OK 成功；其他值见 hal_status_t。
 */
hal_status_t animation_player_resume(animation_player_t *player, uint32_t now_ms);

/**
 * @brief 停止播放并将当前帧索引重置为 0，不清除屏幕。
 * @param player 播放器句柄，可为 NULL。
 */
void animation_player_stop(animation_player_t *player);

/**
 * @brief 查询当前是否正在播放。
 * @param player 播放器句柄，可为 NULL。
 * @return 1 表示正在播放，0 表示未播放或未初始化。
 */
uint8_t animation_player_is_playing(const animation_player_t *player);

#endif /* ANIMATION_H */
