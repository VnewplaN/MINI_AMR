#include "motor.h"
#include "bsp.h"
#include "driver/ledc.h"
#include "esp_err.h"

#define MOTOR_PWM_MODE    LEDC_LOW_SPEED_MODE
#define MOTOR_PWM_TIMER   LEDC_TIMER_0
#define MOTOR_PWM_FREQ_HZ 20000
#define MOTOR_PWM_MAX     1023U

static const ledc_channel_t pwm_channels[MOTOR_COUNT] = {
    [MOTOR_RIGHT] = LEDC_CHANNEL_1,
    [MOTOR_LEFT] = LEDC_CHANNEL_0,
};

const motor_config_t motor_configs[MOTOR_COUNT] = {
    [MOTOR_RIGHT] = {
        .in1_pin = BSP_MOTOR_R_IN1,
        .in2_pin = BSP_MOTOR_R_IN2,
        .pwm_pin = BSP_MOTOR_R_PWM,
    },
    [MOTOR_LEFT] = {
        .in1_pin = BSP_MOTOR_L_IN1,
        .in2_pin = BSP_MOTOR_L_IN2,
        .pwm_pin = BSP_MOTOR_L_PWM,
    },
};

void motor_init(void)
{
    // Hold the TB6612 in standby while configuring the outputs.
    ESP_ERROR_CHECK(gpio_set_level(BSP_MOTOR_STBY, 0));
    const gpio_config_t standby = {
        .pin_bit_mask = 1ULL << BSP_MOTOR_STBY,
        .mode = GPIO_MODE_INPUT_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&standby));

    const ledc_timer_config_t timer = {
        .speed_mode = MOTOR_PWM_MODE,
        .timer_num = MOTOR_PWM_TIMER,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .freq_hz = MOTOR_PWM_FREQ_HZ,
        .clk_cfg = LEDC_USE_APB_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer));

    for (int i = 0; i < MOTOR_COUNT; i++) {
        const motor_config_t *motor = &motor_configs[i];
        ESP_ERROR_CHECK(gpio_set_level(motor->in1_pin, 0));
        ESP_ERROR_CHECK(gpio_set_level(motor->in2_pin, 0));
        ESP_ERROR_CHECK(gpio_set_direction(motor->in1_pin, GPIO_MODE_OUTPUT));
        ESP_ERROR_CHECK(gpio_set_direction(motor->in2_pin, GPIO_MODE_OUTPUT));

        const ledc_channel_config_t pwm = {
            .gpio_num = motor->pwm_pin,
            .speed_mode = MOTOR_PWM_MODE,
            .channel = pwm_channels[i],
            .intr_type = LEDC_INTR_DISABLE,
            .timer_sel = MOTOR_PWM_TIMER,
            .duty = 0,
        };
        ESP_ERROR_CHECK(ledc_channel_config(&pwm));
        ESP_ERROR_CHECK(ledc_stop(MOTOR_PWM_MODE, pwm_channels[i], 1));
    }
}

void motor_set_speed(motor_id_t id, motor_direction_t direction, int speed)
{
//Check ID and direction
   if ((unsigned int)id >= MOTOR_COUNT || (unsigned int)direction >= DIRECTION_COUNT)
   {
    return ESP_ERR_INVALID_ARG;
    }
//Set STBY on
    ESP_ERROR_CHECK(gpio_set_level(BSP_MOTOR_STBY, 1));
    if (direction == MOTOR_STOP)
    {
        ESP_ERROR_CHECK( gpio_set_level(motor_configs[id].in1_pin,0));
        ESP_ERROR_CHECK( gpio_set_level(motor_configs[id].in2_pin,0));
    }
    else if(direction == MOTOR_FORWARD){
        ESP_ERROR_CHECK( gpio_set_level(motor_configs[id].in1_pin,1));
        ESP_ERROR_CHECK( gpio_set_level(motor_configs[id].in2_pin,0));
    }else{
        ESP_ERROR_CHECK( gpio_set_level(motor_configs[id].in1_pin,0));
        ESP_ERROR_CHECK( gpio_set_level(motor_configs[id].in2_pin,1));
    }
}
