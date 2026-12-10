#include "hal_encoder.h"
#include "driver/gpio.h"
#include "driver/pcnt.h"
#include "esp_attr.h"
#include <stddef.h>

/* ESP32 编码器后端：PCNT 硬件正交解码（4 倍频），Z 相用 GPIO 中断计数。 */

#define HAL_ENCODER_PCNT_UNIT   PCNT_UNIT_0
#define HAL_ENCODER_LIMIT       30000

static hal_encoder_t *s_encoder_self;
static int s_z_pin = -1;
static hal_gpio_level_t s_z_active_level = HAL_GPIO_LEVEL_LOW;

static hal_status_t hal_encoder_pin(const hal_gpio_t *gpio, int *num)
{
    int pin;

    if (gpio == NULL || num == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    if (gpio->port == HAL_GPIO_PORT_DIRECT)
    {
        pin = (int)gpio->pin;
    }
    else if ((unsigned int)gpio->port <= (unsigned int)HAL_GPIO_PORT_G)
    {
        if (gpio->pin > 15U)
        {
            return HAL_STATUS_INVALID_ARGUMENT;
        }
        pin = (int)gpio->port * 16 + (int)gpio->pin;
    }
    else
    {
        return HAL_STATUS_UNSUPPORTED;
    }

    if (pin < 0 || !GPIO_IS_VALID_GPIO(pin))
    {
        return HAL_STATUS_UNSUPPORTED;
    }

    *num = pin;
    return HAL_STATUS_OK;
}

static void IRAM_ATTR hal_encoder_z_isr(void *argument)
{
    (void)argument;

    if (s_encoder_self == NULL || s_z_pin < 0)
    {
        return;
    }

    if (gpio_get_level((gpio_num_t)s_z_pin) ==
        (s_z_active_level == HAL_GPIO_LEVEL_HIGH ? 1 : 0))
    {
        s_encoder_self->index_count++;
    }
}

hal_status_t hal_encoder_init(hal_encoder_t *self, const hal_encoder_config_t *config)
{
    pcnt_config_t pcnt_cfg = { 0 };
    gpio_config_t z_cfg = { 0 };
    int pin_a;
    int pin_b;
    int pin_z;
    hal_status_t status;

    if (self == NULL || config == NULL)
    {
        return HAL_STATUS_INVALID_ARGUMENT;
    }

    if (config->id != HAL_ENCODER_1)
    {
        return HAL_STATUS_UNSUPPORTED;
    }

    status = hal_encoder_pin(&config->a, &pin_a);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    status = hal_encoder_pin(&config->b, &pin_b);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    status = hal_encoder_pin(&config->z, &pin_z);
    if (status != HAL_STATUS_OK)
    {
        return status;
    }

    /* 通道 0：A 计数、B 定方向；通道 1 交换，得到四倍频 */
    pcnt_cfg.pulse_gpio_num = pin_a;
    pcnt_cfg.ctrl_gpio_num  = pin_b;
    pcnt_cfg.lctrl_mode     = PCNT_MODE_REVERSE;
    pcnt_cfg.hctrl_mode     = PCNT_MODE_KEEP;
    pcnt_cfg.pos_mode       = PCNT_COUNT_INC;
    pcnt_cfg.neg_mode       = PCNT_COUNT_DEC;
    pcnt_cfg.counter_h_lim  = HAL_ENCODER_LIMIT;
    pcnt_cfg.counter_l_lim  = -HAL_ENCODER_LIMIT;
    pcnt_cfg.unit           = HAL_ENCODER_PCNT_UNIT;
    pcnt_cfg.channel        = PCNT_CHANNEL_0;
    if (pcnt_unit_config(&pcnt_cfg) != ESP_OK)
    {
        return HAL_STATUS_ERROR;
    }

    pcnt_cfg.pulse_gpio_num = pin_b;
    pcnt_cfg.ctrl_gpio_num  = pin_a;
    pcnt_cfg.channel        = PCNT_CHANNEL_1;
    if (pcnt_unit_config(&pcnt_cfg) != ESP_OK)
    {
        return HAL_STATUS_ERROR;
    }

    (void)pcnt_set_filter_value(HAL_ENCODER_PCNT_UNIT, 100);
    (void)pcnt_filter_enable(HAL_ENCODER_PCNT_UNIT);
    (void)pcnt_counter_pause(HAL_ENCODER_PCNT_UNIT);
    (void)pcnt_counter_clear(HAL_ENCODER_PCNT_UNIT);
    (void)pcnt_counter_resume(HAL_ENCODER_PCNT_UNIT);

    z_cfg.pin_bit_mask = 1ULL << (unsigned int)pin_z;
    z_cfg.mode         = GPIO_MODE_INPUT;
    z_cfg.intr_type    = GPIO_INTR_ANYEDGE;
    if (config->z_active_level == HAL_GPIO_LEVEL_LOW)
    {
        z_cfg.pull_up_en = GPIO_PULLUP_ENABLE;
    }
    else
    {
        z_cfg.pull_down_en = GPIO_PULLDOWN_ENABLE;
    }
    if (gpio_config(&z_cfg) != ESP_OK)
    {
        return HAL_STATUS_ERROR;
    }

    {
        esp_err_t isr_result = gpio_install_isr_service(0);

        if (isr_result != ESP_OK && isr_result != ESP_ERR_INVALID_STATE)
        {
            return HAL_STATUS_ERROR;
        }
    }
    if (gpio_isr_handler_add((gpio_num_t)pin_z, hal_encoder_z_isr, NULL) != ESP_OK)
    {
        return HAL_STATUS_ERROR;
    }

    s_encoder_self   = self;
    s_z_pin          = pin_z;
    s_z_active_level = config->z_active_level;

    self->id          = config->id;
    self->index_count = 0U;
    self->initialized = 1U;
    return HAL_STATUS_OK;
}

int16_t hal_encoder_get_raw(const hal_encoder_t *self)
{
    int16_t value = 0;

    (void)self;
    (void)pcnt_get_counter_value(HAL_ENCODER_PCNT_UNIT, &value);
    return value;
}

void hal_encoder_clear_raw(hal_encoder_t *self)
{
    (void)self;

    (void)pcnt_counter_pause(HAL_ENCODER_PCNT_UNIT);
    (void)pcnt_counter_clear(HAL_ENCODER_PCNT_UNIT);
    (void)pcnt_counter_resume(HAL_ENCODER_PCNT_UNIT);
}

uint32_t hal_encoder_get_index_count(const hal_encoder_t *self)
{
    return (self != NULL) ? self->index_count : 0U;
}

void hal_encoder_clear_index_count(hal_encoder_t *self)
{
    if (self != NULL)
    {
        self->index_count = 0U;
    }
}
