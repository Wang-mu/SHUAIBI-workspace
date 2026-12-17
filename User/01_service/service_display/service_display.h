#ifndef SERVICE_DISPLAY_H
#define SERVICE_DISPLAY_H

#include <stdint.h>

/* ========================== SERVICE DISPLAY ==========================
 *
 * 职责：管理屏幕显示业务，决定当前显示什么内容。
 * 调用链：App -> Service_DISPLAY -> Display Driver -> LCD Driver -> HAL
 * ==================================================================== */

typedef enum
{
    SERVICE_DISPLAY_EYE_NORMAL = 0, /**< 普通睁眼 */
    SERVICE_DISPLAY_EYE_HALF,       /**< 半睁眼 */
    SERVICE_DISPLAY_EYE_CLOSED,     /**< 闭眼 */
    SERVICE_DISPLAY_EYE_HAPPY,      /**< 开心笑眼 */
    SERVICE_DISPLAY_EYE_SURPRISED,  /**< 惊讶 */
    SERVICE_DISPLAY_EYE_ANGRY,      /**< 生气 */
    SERVICE_DISPLAY_EYE_SLEEPY,     /**< 困倦 */
    SERVICE_DISPLAY_EYE_HEART,      /**< 爱心眼 */
    SERVICE_DISPLAY_EYE_COUNT       /**< 表情数量 */
} service_display_eye_t;

/**
 * @brief 初始化显示服务并显示第一张图片。
 * @return 0 成功，非 0 失败。
 */
int service_display_init(void);

/**
 * @brief 在屏幕中央显示默认眼睛（普通睁眼）。
 * @return 0 成功，非 0 失败。
 */
int service_display_show_eye(void);

/**
 * @brief 显示指定表情的眼睛图片。
 * @param expression 眼睛表情，不能超过 SERVICE_DISPLAY_EYE_COUNT。
 * @return 0 成功，非 0 失败。
 */
int service_display_show_eye_expression(service_display_eye_t expression);

/**
 * @brief 周期处理表情自动轮播，需要在主循环中重复调用。
 * @param now_ms 当前毫秒时间。
 */
void service_display_process(uint32_t now_ms);

/**
 * @brief 获取表情数量。
 * @return 当前可用的眼睛表情数量。
 */
uint32_t service_display_eye_count(void);

/**
 * @brief 获取表情名称，用于日志和调试。
 * @param expression 眼睛表情。
 * @return 静态字符串，不会为 NULL。
 */
const char *service_display_eye_name(service_display_eye_t expression);

#endif /* SERVICE_DISPLAY_H */
