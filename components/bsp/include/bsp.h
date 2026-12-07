/*
 * Board Support Package: pin map and board initialization interface.
 * Drivers use these definitions; update them when wiring changes.
 * Wiring: https://github.com/dungtsbb/autonomy_robot/blob/main/hardware/pinout.md
 */
#ifndef _BSP_H_
#define _BSP_H_

#include "driver/gpio.h"

// TB6612 channel A: right motor.
#define BSP_MOTOR_R_PWM  GPIO_NUM_25
#define BSP_MOTOR_R_IN1  GPIO_NUM_26
#define BSP_MOTOR_R_IN2  GPIO_NUM_27

// TB6612 channel B: left motor.
#define BSP_MOTOR_L_PWM  GPIO_NUM_32
#define BSP_MOTOR_L_IN1  GPIO_NUM_33
#define BSP_MOTOR_L_IN2  GPIO_NUM_14

// Shared standby pin (GPIO12 is a boot strapping pin).
#define BSP_MOTOR_STBY   GPIO_NUM_12

// Single-channel encoders: count one rising edge per pulse (unsigned).
#define BSP_ENCODER_L    GPIO_NUM_18
#define BSP_ENCODER_R    GPIO_NUM_19
#define BSP_ENCODER_PULL_MODE GPIO_PULLUP_ONLY

// Nominal values from the wiring reference. Verify on the actual robot.
#define BSP_ENCODER_PULSES_PER_MOTOR_REV 20U
#define BSP_ENCODER_GEAR_RATIO          (4123.0f / 88.0f)
#define BSP_ENCODER_PULSES_PER_WHEEL_REV \
    (BSP_ENCODER_PULSES_PER_MOTOR_REV * BSP_ENCODER_GEAR_RATIO)

#endif
