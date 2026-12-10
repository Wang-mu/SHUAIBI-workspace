# service_ota

App 侧固件升级服务。只负责升级业务流程，不实现 Bootloader，也不直接操作寄存器。

## 职责

- 维护升级状态机。
- 通过 Communication 组件接收升级数据。
- 校验镜像长度、版本和 CRC。
- 调用 `User/03_driver/flash/` 写入暂存区。
- 设置升级标志并请求复位。
- 向 `User/00_app/` 提供启动、处理、中止和状态查询接口。

## 后续文件

- `service_ota.c`
- `service_ota.h`
- `service_ota_config.h`（需要时再建）

## 不放在这里

- Bootloader：独立工程，建议放在仓库顶层 `Bootloader/`。
- UART/CAN 等收发驱动：`User/03_driver/`。
- 协议组帧和解析：`User/07_components/communication/`。
- Flash 擦除和写入：`User/03_driver/flash/`。

## 计划接口

```c
void service_ota_init(void);
void service_ota_start(void);
void service_ota_process(void);
void service_ota_abort(void);
service_ota_status_t service_ota_get_status(void);
```
