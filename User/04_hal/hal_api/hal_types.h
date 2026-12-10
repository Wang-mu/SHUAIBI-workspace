#ifndef HAL_TYPES_H
#define HAL_TYPES_H

typedef enum
{
    HAL_STATUS_OK = 0,
    HAL_STATUS_INVALID_ARGUMENT,
    HAL_STATUS_UNSUPPORTED,
    HAL_STATUS_TIMEOUT,
    HAL_STATUS_ERROR
} hal_status_t;

#endif
