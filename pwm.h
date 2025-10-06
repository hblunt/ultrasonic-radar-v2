#ifndef PWM_H
#define PWM_H

#include <stdint.h>
#include <stdbool.h>

/******************************************************************************
 * PWM Module - PWM0 Generator 1 on PF2/PF3
 *
 * Purpose: Control servo motor and piezo buzzer using hardware PWM
 *
 * Servo Motor (PF2 - M0PWM2):
 *   - Frequency: 50Hz (20ms period)
 *   - Pulse width: 1ms (0�) to 2ms (180�)
 *   - 1.5ms = 90� (center position)
 *
 * Buzzer (PF3 - M0PWM3):
 *   - Frequency: 2kHz - 4kHz (audible tone)
 *   - Duty cycle: 50% for beep
 *
 * Hardware:
 *   - PWM0 Module 0, Generator 1
 *   - PF2: M0PWM2 (Pin 44) - Servo
 *   - PF3: M0PWM3 (Pin 45) - Buzzer
 *
 * Registers Used:
 *   - RCGCPWM: Enable PWM0 clock
 *   - RCGCGPIO: Enable GPIOF clock
 *   - PWM0_CTL: PWM control
 *   - PWM0_1_GENA/GENB: Generator A/B control
 *   - PWM0_1_LOAD: PWM period
 *   - PWM0_1_CMPA/CMPB: Compare values (pulse width)
 *   - PWM0_ENABLE: Enable PWM outputs
 *****************************************************************************/

// Servo angle limits (degrees)
#define SERVO_MIN_ANGLE     0
#define SERVO_MAX_ANGLE     180

// Buzzer frequency (Hz)
#define BUZZER_FREQ         3000

/******************************************************************************
 * Function: PWM_Init
 * Description: Initialize PWM0 Generator 1 for servo and buzzer control
 * Parameters: None
 * Returns: None
 *****************************************************************************/
void PWM_Init(void);

/******************************************************************************
 * Function: PWM_SetServoAngle
 * Description: Set servo motor angle (0-180 degrees)
 * Parameters: angle - desired angle in degrees (0-180)
 * Returns: None
 *****************************************************************************/
void PWM_SetServoAngle(uint16_t angle);

/******************************************************************************
 * Function: PWM_BuzzerOn
 * Description: Turn buzzer on at configured frequency
 * Parameters: None
 * Returns: None
 *****************************************************************************/
void PWM_BuzzerOn(void);

/******************************************************************************
 * Function: PWM_BuzzerOff
 * Description: Turn buzzer off
 * Parameters: None
 * Returns: None
 *****************************************************************************/
void PWM_BuzzerOff(void);

/******************************************************************************
 * Function: PWM_BuzzerBeep
 * Description: Generate a short beep (non-blocking)
 * Parameters: duration_ms - beep duration in milliseconds
 * Returns: None
 * Note: Uses ES_msDelay for blocking delay
 *****************************************************************************/
void PWM_BuzzerBeep(uint16_t duration_ms);

#endif // PWM_H
