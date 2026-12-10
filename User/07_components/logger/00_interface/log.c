#include "log.h"

#include <stddef.h>
#include <stdarg.h>

#if LOG_USE_RTT
#include "SEGGER_RTT.h"
#endif

#if LOG_USE_UART
#include <stdio.h>
#endif

#if LOG_USE_RTEDBG
#include "rte_app.fmt.h"
#include "rte_system_fmt.h"
#include "rtedbg.h"
#endif

static int log_vprintf_raw(const char *format, va_list args)
{
#if LOG_USE_RTT
    return SEGGER_RTT_vprintf(0, format, &args);
#elif LOG_USE_UART
    return vprintf(format, args);
#else
    (void)format;
    (void)args;
    return 0;
#endif
}

static void log_message(const char *tag, const char *format, va_list args)
{
    if (format == NULL)
    {
        return;
    }

    log_write(tag);
    (void)log_vprintf_raw(format, args);
    log_write("\r\n");
}

void log_init(void)
{
#if LOG_USE_RTT
    SEGGER_RTT_Init();
#endif

#if LOG_USE_RTEDBG
    rte_init(RTE_FORCE_ENABLE_ALL_FILTERS, RTE_RESTART_LOGGING);
#endif
}

void log_write(const char *text)
{
    if (text == NULL)
    {
        return;
    }

#if LOG_USE_RTT
    (void)SEGGER_RTT_WriteString(0, text);
#elif LOG_USE_UART
    (void)printf("%s", text);
#else
    (void)text;
#endif
}

int log_printf(const char *format, ...)
{
    va_list args;
    int result;

    if (format == NULL)
    {
        return -1;
    }

    va_start(args, format);
    result = log_vprintf_raw(format, args);
    va_end(args);
    return result;
}

void log_error(const char *format, ...)
{
    va_list args;

    va_start(args, format);
    log_message("[ERR] ", format, args);
    va_end(args);
}

void log_warn(const char *format, ...)
{
    va_list args;

    va_start(args, format);
    log_message("[WRN] ", format, args);
    va_end(args);
}

void log_info(const char *format, ...)
{
    va_list args;

    va_start(args, format);
    log_message("[INF] ", format, args);
    va_end(args);
}

void log_debug(const char *format, ...)
{
    va_list args;

    va_start(args, format);
    log_message("[DBG] ", format, args);
    va_end(args);
}

void log_event(uint32_t fmt_id, uint32_t filter)
{
#if LOG_USE_RTEDBG
    RTE_MSG0(fmt_id, filter);
#else
    (void)fmt_id;
    (void)filter;
#endif
}

void log_value(uint32_t fmt_id, uint32_t filter, uint32_t value)
{
#if LOG_USE_RTEDBG
    RTE_MSG1(fmt_id, filter, value);
#else
    (void)fmt_id;
    (void)filter;
    (void)value;
#endif
}

void log_string_event(uint32_t fmt_id, uint32_t filter, const char *text)
{
    if (text == NULL)
    {
        return;
    }

#if LOG_USE_RTEDBG
    RTE_STRING(fmt_id, filter, text);
#else
    (void)fmt_id;
    (void)filter;
    (void)text;
#endif
}

void log_timestamp(void)
{
#if LOG_USE_RTEDBG
    rte_long_timestamp();
#endif
}
