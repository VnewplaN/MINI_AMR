#include "bsp.h"
#include "motor.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void app_main(void)
{
    ESP_LOGI("motor_test", "Initializing motors");
    motor_init();
    ESP_LOGI("motor_test", "STBY GPIO%d after init: %d",
             BSP_MOTOR_STBY, gpio_get_level(BSP_MOTOR_STBY));
    ESP_LOGI("motor_test", "Running both motors at 100%% PWM continuously");
    while (1) {
        motor_set_speed(motor_configs[MOTOR_LEFT], MOTOR_FORWARD, 100);
        motor_set_speed(motor_configs[MOTOR_RIGHT], MOTOR_FORWARD, 100);
        ESP_LOGI("motor_test", "STBY GPIO%d while running: %d",
                 BSP_MOTOR_STBY, gpio_get_level(BSP_MOTOR_STBY));
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
