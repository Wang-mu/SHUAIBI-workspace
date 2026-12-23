#ifndef SERVICE_DISPLAY_H
#define SERVICE_DISPLAY_H

#include <stdint.h>

/* ========================== SERVICE DISPLAY ==========================
 *
 * 职责：管理屏幕显示业务，决定当前显示什么内容。
 * 当前内容为程序实时绘制的 Eilik 风格眼睛：左右眼各自独立眨眼和游移。
 * 调用链：App -> Service_DISPLAY -> Display Driver -> LCD Driver -> HAL
 * ==================================================================== */

/**
 * @brief 初始化显示服务，绘制圆形黑脸和两只睁开的眼睛。
 * @return 0 成功，非 0 失败。
 */
int service_display_init(void);

/**
 * @brief 重置为正面睁眼，并重新开始左右眼独立动画。
 * @return 0 成功，非 0 失败。
 */
int service_display_show_eye(void);

/**
 * @brief 周期处理左右眼独立眨眼和游移，需要在主循环中重复调用。
 * @param now_ms 当前毫秒时间。
 */
void service_display_process(uint32_t now_ms);

#endif /* SERVICE_DISPLAY_H */
