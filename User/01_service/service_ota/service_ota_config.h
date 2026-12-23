#ifndef SERVICE_OTA_CONFIG_H
#define SERVICE_OTA_CONFIG_H

/* ============================ OTA 服务配置 ============================ */
/* 镜像最大长度：与 Ports/Project/ESP-IDF/partitions.csv 的 ota 分区一致。 */
#ifndef SERVICE_OTA_MAX_IMAGE_SIZE
#define SERVICE_OTA_MAX_IMAGE_SIZE       0x1E0000UL
#endif

/* 单个 OTA_DATA 帧允许的最大分片长度。
 * payload = TLV(chunk_seq) 4B + TLV(chunk_data) 2+N = 6+N <= 64B。 */
#ifndef SERVICE_OTA_MAX_CHUNK
#define SERVICE_OTA_MAX_CHUNK            48U
#endif

/* 校验通过后延迟多久复位，留出 ACK 发出的时间。 */
#ifndef SERVICE_OTA_REBOOT_DELAY_MS
#define SERVICE_OTA_REBOOT_DELAY_MS      200U
#endif

#endif /* SERVICE_OTA_CONFIG_H */
