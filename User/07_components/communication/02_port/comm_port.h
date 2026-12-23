#ifndef COMM_PORT_H
#define COMM_PORT_H

#include <stdint.h>

/* ========================== 协议移植回调 ==========================
 *
 * 01_core 不感知具体平台，全部 I/O 与时间通过本结构注入：
 *   头侧   -> service_uart + osal_get_tick_ms + sys_critical_*
 *   身子侧 -> 裸机 UART + 1ms tick + 关中断
 * 回调由 01_service/service_link 组装，01_core 只保存指针。
 * 纯数据结构，不 include 任何平台头文件。
 * ================================================================ */

typedef struct
{
    /**
     * @brief 发送一段字节流，阻塞直到发完。
     * @param data 待发送数据。
     * @param length 数据长度。
     * @param context 用户上下文。
     * @return 0 成功，非 0 失败。
     */
    int (*send_bytes)(const uint8_t *data, uint32_t length, void *context);

    /**
     * @brief 从接收缓冲读取最多 length 个字节，立即返回实际读取数。
     * @param buffer 接收缓冲。
     * @param length 缓冲容量。
     * @param context 用户上下文。
     * @return 实际读取的字节数。
     */
    uint32_t (*read_bytes)(uint8_t *buffer, uint32_t length, void *context);

    /**
     * @brief 获取毫秒时基（用于帧超时、心跳与失联判定）。
     * @param context 用户上下文。
     * @return 当前毫秒计数，允许 wrap-around。
     */
    uint32_t (*get_tick_ms)(void *context);

    /**
     * @brief 临界区开关。
     * @param context 用户上下文。
     * @param enter 非 0 进入临界区，0 退出。
     */
    void (*critical)(void *context, uint8_t enter);

    void *context;
} comm_port_t;

#endif /* COMM_PORT_H */
