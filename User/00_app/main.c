#include "app.h"
#include "sys_init.h"

/* 芯片无关的启动顺序；ESP-IDF 的 app_main() 也在本文件底部提供。 */
void app_entry(void)
{
    sys_init();
    app_init();
    app_start();
}

#if defined(ESP_PLATFORM)
/* ESP-IDF fixed entry. It stays in User/00_app with the application entry. */
void app_main(void)
{
    app_entry();
}
#endif
