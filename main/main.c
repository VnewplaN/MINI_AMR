#include "bsp.h"
#include "encoder.h"
#include "motor.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static void encoder_test(int target_duty_percent)
{
    encoder_init();
    ESP_LOGI("encoder_test", "Commanding both motors forward at %d%% duty", target_duty_percent);
    motor_set_speed(MOTOR_LEFT, MOTOR_FORWARD, target_duty_percent);
    motor_set_speed(MOTOR_RIGHT, MOTOR_FORWARD, target_duty_percent);

    while (1) {
        int left_count;
        int right_count;
        float left_rpm;
        float right_rpm;
        ESP_ERROR_CHECK(encoder_read_count(ENCODER_LEFT, &left_count));
        ESP_ERROR_CHECK(encoder_read_count(ENCODER_RIGHT, &right_count));
        ESP_ERROR_CHECK(encoder_read_rpm(ENCODER_LEFT, &left_rpm));
        ESP_ERROR_CHECK(encoder_read_rpm(ENCODER_RIGHT, &right_rpm));
        ESP_LOGI("encoder_test", "Left=%d pulses, %.1f RPM | Right=%d pulses, %.1f RPM",
                 left_count, left_rpm, right_count, right_rpm);
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}

void app_main(void)
{
    const bool run_encoder_test = true;
    const char *const wheel_names[MOTOR_COUNT] = {
        [MOTOR_LEFT] = "Left",
        [MOTOR_RIGHT] = "Right",
    };
    const int target_duty_percent = 50;

    ESP_LOGI("motor_test", "Initializing motors");
    motor_init();

    ESP_LOGI("motor_test", "STBY GPIO%d after init: %d",
             BSP_MOTOR_STBY, gpio_get_level(BSP_MOTOR_STBY));
    if (run_encoder_test) {
        encoder_test(target_duty_percent);
        return;
    }

    ESP_LOGI("motor_test", "Commanding both motors forward at %d%% duty", target_duty_percent);
    while (1) {
        motor_set_speed(MOTOR_LEFT, MOTOR_FORWARD, target_duty_percent);
        motor_set_speed(MOTOR_RIGHT, MOTOR_FORWARD, target_duty_percent);
        for (int id = 0; id < MOTOR_COUNT; id++) {
            motor_pin_levels_t levels;
            ESP_ERROR_CHECK(motor_read_pin_levels(id, &levels));
            ESP_LOGI("motor_test", "%s: IN1=%d, IN2=%d, PWM sample=%d, STBY=%d",
                     wheel_names[id], levels.in1, levels.in2, levels.pwm, levels.standby);
        }
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
