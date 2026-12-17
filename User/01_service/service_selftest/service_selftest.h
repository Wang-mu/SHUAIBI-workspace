#ifndef SERVICE_SELFTEST_H
#define SERVICE_SELFTEST_H

#include <stdint.h>

/* ========================== SERVICE SELFTEST ==========================
 *
 * 职责：验证板载 LED 是否正常；屏幕显示由 service_display 负责。
 * 调用链：App -> Service_SELFTEST -> LED Driver -> HAL
 * 返回值：0 成功，非 0 失败。
 * ==================================================================== */

int  service_selftest_init(void);
void service_selftest_process(uint32_t now_ms);

#endif /* SERVICE_SELFTEST_H */
