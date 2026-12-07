#include "motor.h"
#include "bsp.h"
#include "driver/ledc.h"
#include "esp_err.h"
#include "esp_log.h"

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
        const gpio_config_t direction_pins = {
            .pin_bit_mask = (1ULL << motor->in1_pin) | (1ULL << motor->in2_pin),
            .mode = GPIO_MODE_INPUT_OUTPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE,
        };

        ESP_ERROR_CHECK(gpio_set_level(motor->in1_pin, 0));
        ESP_ERROR_CHECK(gpio_set_level(motor->in2_pin, 0));
        ESP_ERROR_CHECK(gpio_config(&direction_pins));

        const ledc_channel_config_t pwm = {
            .gpio_num = motor->pwm_pin,
            .speed_mode = MOTOR_PWM_MODE,
            .channel = pwm_channels[i],
            .intr_type = LEDC_INTR_DISABLE,
            .timer_sel = MOTOR_PWM_TIMER,
            .duty = 0,
        };
        ESP_ERROR_CHECK(ledc_channel_config(&pwm));
        ESP_ERROR_CHECK(gpio_input_enable(motor->pwm_pin));
        ESP_ERROR_CHECK(ledc_stop(MOTOR_PWM_MODE, pwm_channels[i], 1));
    }
}

esp_err_t motor_read_pin_levels(motor_id_t id, motor_pin_levels_t *levels)
{
    if ((unsigned int)id >= MOTOR_COUNT || levels == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    const uint32_t duty = ledc_get_duty(MOTOR_PWM_MODE, pwm_channels[id]);
    const motor_config_t *motor = &motor_configs[id];
    *levels = (motor_pin_levels_t){
        .in1 = gpio_get_level(motor->in1_pin),
        .in2 = gpio_get_level(motor->in2_pin),
        .pwm = gpio_get_level(motor->pwm_pin),
        .standby = gpio_get_level(BSP_MOTOR_STBY),
    };
    ESP_LOGI("STBY status", "Motor %u: STBY=%d", (unsigned int)id, levels->standby);
    ESP_LOGI("PIN status", "Motor %u: IN1=%d, IN2=%d, PWM sample=%d",
             (unsigned int)id, levels->in1, levels->in2, levels->pwm);
    ESP_LOGI("Motor", "Motor %u: duty=%lu/%u",
             (unsigned int)id, (unsigned long)duty, MOTOR_PWM_MAX);

    return ESP_OK;
}

void motor_set_speed(motor_id_t id, motor_direction_t direction, int speed)
{
    if ((unsigned int)id >= MOTOR_COUNT) {
        ESP_LOGE("motor", "Invalid motor ID: %d", (int)id);
        return;
    }
    if ((unsigned int)direction >= DIRECTION_COUNT) {
        ESP_LOGE("motor", "Invalid motor direction: %d (motor ID: %d)",
                 (int)direction, (int)id);
        return;
    }
    //clamp speed
    if(speed < 0){
        speed = 0;
    }else if(speed > 100){
        speed = 100;
    }
    const ledc_channel_t channel = pwm_channels[id];
    const uint32_t duty = (uint32_t)speed * MOTOR_PWM_MAX / 100U;

    ESP_ERROR_CHECK(ledc_set_duty(MOTOR_PWM_MODE, channel, duty));
    ESP_ERROR_CHECK(ledc_update_duty(MOTOR_PWM_MODE, channel));
    //Set STBY on
    ESP_ERROR_CHECK(gpio_set_level(BSP_MOTOR_STBY, 1));
    if (direction == MOTOR_STOP || speed < 0)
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

void motor_pid_set_speed(motor_id_t id, motor_direction_t direction, int speed)
{
    if ((unsigned int)id >= MOTOR_COUNT) {
        ESP_LOGE("motor", "Invalid motor ID: %d", (int)id);
        return;
    }
    if ((unsigned int)direction >= DIRECTION_COUNT) {
        ESP_LOGE("motor", "Invalid motor direction: %d (motor ID: %d)",
                 (int)direction, (int)id);
        return;
    }
    //clamp speed
    if(speed < 0){
        speed = 0;
    }else if(speed > 100){
        speed = 100;
    }
    const ledc_channel_t channel = pwm_channels[id];
    const uint32_t duty = (uint32_t)speed * MOTOR_PWM_MAX / 100U;

    ESP_ERROR_CHECK(ledc_set_duty(MOTOR_PWM_MODE, channel, duty));
    ESP_ERROR_CHECK(ledc_update_duty(MOTOR_PWM_MODE, channel));
    //Set STBY on
    ESP_ERROR_CHECK(gpio_set_level(BSP_MOTOR_STBY, 1));
    if (direction == MOTOR_STOP || speed < 0)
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
