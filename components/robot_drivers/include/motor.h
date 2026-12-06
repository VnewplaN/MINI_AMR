/*
 * TB6612 motor channels and their GPIO configuration.
 */
#ifndef MINI_AMR_MOTOR_H
#define MINI_AMR_MOTOR_H

#include "driver/gpio.h"

typedef enum motor {
    MOTOR_RIGHT,
    MOTOR_LEFT,
    MOTOR_COUNT
} motor_id_t;

typedef struct {
    gpio_num_t in1_pin;
    gpio_num_t in2_pin;
    gpio_num_t pwm_pin;
} motor_config_t;

typedef enum
{
    MOTOR_STOP = 0,
    MOTOR_FORWARD,
    MOTOR_BACKWARD,
    DIRECTION_COUNT
} motor_direction_t;

// Index by MOTOR_RIGHT or MOTOR_LEFT. STBY is shared by both channels.
extern const motor_config_t motor_configs[MOTOR_COUNT];

// Configure both motor channels and leave the TB6612 in standby.
void motor_init(void);

// Call after motor_init(). Pass a motor_configs entry and PWM duty (0-100%).
// MOTOR_STOP or speed <= 0 leaves the selected motor coasting.
void motor_set_speed(motor_config_t motor, motor_direction_t direction, int speed);
#endif
