#ifndef SERVICE_DISPLAY_CONFIG_H
#define SERVICE_DISPLAY_CONFIG_H

/* 显示服务使用的背景色（RGB565）。 */
#ifndef SERVICE_DISPLAY_BACKGROUND_COLOR
#define SERVICE_DISPLAY_BACKGROUND_COLOR   0x0000U
#endif

/* 眼睛图片的屏幕适配方式，默认等比完整居中显示。 */
#ifndef SERVICE_DISPLAY_EYE_FIT
#define SERVICE_DISPLAY_EYE_FIT            DISPLAY_FIT_CONTAIN
#endif

/* 自动循环中普通眼和表情的保持时长（毫秒）。 */
#ifndef SERVICE_DISPLAY_FRAME_MS
#define SERVICE_DISPLAY_FRAME_MS          1200U
#endif

/* 眨眼半闭帧和闭合帧的保持时长（毫秒）。 */
#ifndef SERVICE_DISPLAY_BLINK_HALF_MS
#define SERVICE_DISPLAY_BLINK_HALF_MS     35U
#endif

#ifndef SERVICE_DISPLAY_BLINK_CLOSED_MS
#define SERVICE_DISPLAY_BLINK_CLOSED_MS   55U
#endif

/* 1：主循环自动播放眨眼和表情循环；0：只显示手动指定的表情。 */
#ifndef SERVICE_DISPLAY_AUTO_CYCLE
#define SERVICE_DISPLAY_AUTO_CYCLE        1
#endif

#endif /* SERVICE_DISPLAY_CONFIG_H */
