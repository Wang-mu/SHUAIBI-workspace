#ifndef LOG_H
#define LOG_H

#include <stdint.h>
#include "log_config.h"

void log_init(void);

void log_write(const char *text);
int log_printf(const char *format, ...);

/* 分级日志：自动添加级别前缀和 CRLF。 */
void log_error(const char *format, ...);
void log_warn(const char *format, ...);
void log_info(const char *format, ...);
void log_debug(const char *format, ...);

void log_event(uint32_t fmt_id, uint32_t filter);
void log_value(uint32_t fmt_id, uint32_t filter, uint32_t value);
void log_string_event(uint32_t fmt_id, uint32_t filter, const char *text);
void log_timestamp(void);

#endif
