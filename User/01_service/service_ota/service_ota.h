#ifndef SERVICE_OTA_H
#define SERVICE_OTA_H

#include <stdint.h>

/* ============================ OTA 升级服务 ============================
 *
 * 位置：01_service/，只负责升级业务流程，不实现 Bootloader，
 * 也不直接操作寄存器或 include HAL。
 * 接收通道复用 07_components/communication 的 OTA_* 分片帧，
 * 由 service_link 分发；镜像擦写交给 03_driver/flash/。
 *
 * 计划接口与 User/01_service/README.md 的 service_ota 设计稿一致。
 * 返回值：0 成功，非 0 失败。
 * ================================================================== */

typedef enum
{
    SERVICE_OTA_IDLE = 0,
    SERVICE_OTA_RECEIVING,
    SERVICE_OTA_READY,      /* 校验通过，等待复位 */
    SERVICE_OTA_ERROR
} service_ota_status_t;

/**
 * @brief 初始化升级服务，向 service_link 注册 OTA_* 命令处理器。
 * @return 0 成功，非 0 注册失败。
 * @note 需在 service_link_init() 之后调用。
 */
int service_ota_init(void);

/**
 * @brief 允许接收升级（abort 后需重新调用才会再次进入接收态）。
 */
void service_ota_start(void);

/**
 * @brief 周期处理：链路失联时中止升级，校验通过后延迟复位。
 * @param now_ms 当前毫秒时间，由通信任务传入。
 */
void service_ota_process(uint32_t now_ms);

/**
 * @brief 中止当前升级并回到空闲态。
 */
void service_ota_abort(void);

/**
 * @brief 查询升级状态。
 * @return 当前 service_ota_status_t。
 */
service_ota_status_t service_ota_get_status(void);

#endif /* SERVICE_OTA_H */
