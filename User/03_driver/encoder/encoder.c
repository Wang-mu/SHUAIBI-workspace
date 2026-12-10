#include "encoder.h"
#include <stddef.h>

static encoder_t s_encoder_default;

encoder_t *encoder_get_default(void)
{
    return &s_encoder_default;
}

hal_status_t encoder_init(encoder_t *self, const encoder_config_t *config)
{
    hal_status_t status;

    if (self == NULL || config == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    status = hal_encoder_init(&self->hal, &config->hal);
    if (status != HAL_STATUS_OK)
    {
        self->ready = 0U;
        return status;
    }

    self->ppr      = config->ppr;
    self->last_raw = hal_encoder_get_raw(&self->hal);
    self->count    = 0;
    self->delta    = 0;
    self->ready    = 1U;

    return HAL_STATUS_OK;
}

void encoder_process(encoder_t *self)
{
    int16_t raw;
    int16_t diff;

    if (self == NULL || self->ready == 0U)
    {
        return;
    }

    raw  = hal_encoder_get_raw(&self->hal);
    diff = (int16_t)(raw - self->last_raw);

    self->last_raw = raw;
    self->count   += diff;
    self->delta   += diff;
}

int32_t encoder_get_count(const encoder_t *self)
{
    if (self == NULL)
    {
        return 0;
    }

    return self->count;
}

int32_t encoder_take_delta(encoder_t *self)
{
    int32_t delta;

    if (self == NULL)
    {
        return 0;
    }

    delta       = self->delta;
    self->delta = 0;
    return delta;
}

uint32_t encoder_get_index_count(const encoder_t *self)
{
    if (self == NULL)
    {
        return 0U;
    }

    return hal_encoder_get_index_count(&self->hal);
}

void encoder_reset(encoder_t *self)
{
    if (self == NULL || self->ready == 0U)
    {
        return;
    }

    hal_encoder_clear_raw(&self->hal);
    hal_encoder_clear_index_count(&self->hal);

    self->last_raw = 0;
    self->count    = 0;
    self->delta    = 0;
}
