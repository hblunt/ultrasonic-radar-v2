#include "pwm.h"
#include "TM4C129.h"
#include "ES.h"

// PWM Configuration Constants
// System clock: 120MHz
// PWM divider: /64
// PWM clock: 120MHz / 64 = 1.875MHz

#define PWM_CLOCK_DIV       64
#define PWM_CLOCK_FREQ      (120000000 / PWM_CLOCK_DIV)  // 1,875,000 Hz

// Servo: 50Hz (20ms period)
// Load value = PWM_CLOCK_FREQ / 50 = 37,500
#define SERVO_LOAD          37500

// Pulse widths for servo (in PWM clock cycles)
// 1ms = 1875 cycles (0 degrees)
// 1.5ms = 2812.5 cycles (90 degrees)
// 2ms = 3750 cycles (180 degrees)
#define SERVO_MIN_PULSE     1875    // 1ms
#define SERVO_MAX_PULSE     3750    // 2ms

// Buzzer: 3kHz tone
// Load value = PWM_CLOCK_FREQ / 3000 = 625
#define BUZZER_LOAD         (PWM_CLOCK_FREQ / BUZZER_FREQ)
#define BUZZER_DUTY         (BUZZER_LOAD / 2)    // 50% duty cycle

/******************************************************************************
 * PWM_Init
 * Initialize PWM0 Generator 1 for servo (PF2) and Generator 2 for buzzer (PG0)
 *****************************************************************************/
void PWM_Init(void) {
    // 1. Enable clocks
    SYSCTL->RCGCPWM |= (1 << 0);     // Enable PWM0 clock
    SYSCTL->RCGCGPIO |= (1 << 5);    // Enable GPIOF clock (for servo)
    SYSCTL->RCGCGPIO |= (1 << 6);    // Enable GPIOG clock (for buzzer)

    // Wait for peripherals to be ready
    while ((SYSCTL->PRPWM & (1 << 0)) == 0);
    while ((SYSCTL->PRGPIO & (1 << 5)) == 0);
    while ((SYSCTL->PRGPIO & (1 << 6)) == 0);

    // 2. Configure PWM clock divider to /64
    PWM0->CC = 0x00000105;           // Set divider to /64 (USEPWMDIV | PWMDIV=5)

    // 3. Disable PWM0 Generators 1 and 2 during configuration
    PWM0->_1_CTL = 0;
    PWM0->_2_CTL = 0;

    // 4. Configure Generator 1 (Servo on PF2 - M0PWM2)
    PWM0->_1_GENA = (0x3 << 2) | (0x2 << 6);    // ACTLOAD=3 (high), ACTCMPAD=2 (low)
    PWM0->_1_LOAD = SERVO_LOAD - 1;             // 50Hz for servo
    PWM0->_1_CMPA = SERVO_LOAD - 2812;          // Start at center position (90 deg)

    // 5. Configure Generator 2 (Buzzer on PG0 - M0PWM4)
    PWM0->_2_GENA = (0x3 << 2) | (0x2 << 6);    // ACTLOAD=3 (high), ACTCMPAD=2 (low)
    PWM0->_2_LOAD = BUZZER_LOAD - 1;            // 3kHz for buzzer
    PWM0->_2_CMPA = BUZZER_LOAD - 1;            // Off initially (0% duty)

    // 6. Configure GPIO PF2 for servo PWM
    GPIOF_AHB->DIR |= (1 << 2);                 // Set as output
    GPIOF_AHB->AFSEL |= (1 << 2);               // Enable alternate function
    GPIOF_AHB->PCTL &= ~0x00000F00;             // Clear PMC2
    GPIOF_AHB->PCTL |= 0x00000600;              // PMC2=6 (M0PWM2)
    GPIOF_AHB->DEN |= (1 << 2);                 // Digital enable

    // 7. Configure GPIO PG0 for buzzer PWM
    GPIOG_AHB->DIR |= (1 << 0);                 // Set as output
    GPIOG_AHB->AFSEL |= (1 << 0);               // Enable alternate function
    GPIOG_AHB->PCTL &= ~0x0000000F;             // Clear PMC0
    GPIOG_AHB->PCTL |= 0x00000006;              // PMC0=6 (M0PWM4)
    GPIOG_AHB->DEN |= (1 << 0);                 // Digital enable

    // 8. Enable Generators 1 and 2
    PWM0->_1_CTL = (1 << 0);                    // Enable Generator 1
    PWM0->_2_CTL = (1 << 0);                    // Enable Generator 2

    // 9. Enable PWM2 (servo) and PWM4 (buzzer) outputs
    PWM0->ENABLE |= (1 << 2) | (1 << 4);
}

/******************************************************************************
 * PWM_SetServoAngle
 * Set servo angle (0-180 degrees)
 *****************************************************************************/
void PWM_SetServoAngle(uint16_t angle) {
    uint32_t pulse_width;

    // Constrain angle to valid range
    if (angle > SERVO_MAX_ANGLE) {
        angle = SERVO_MAX_ANGLE;
    }

    // Calculate pulse width based on angle
    // Linear interpolation: pulse = MIN + (angle / 180) * (MAX - MIN)
    pulse_width = SERVO_MIN_PULSE + ((angle * (SERVO_MAX_PULSE - SERVO_MIN_PULSE)) / 180);

    // Set compare value (LOAD - pulse_width for down-count mode)
    PWM0->_1_CMPA = SERVO_LOAD - pulse_width;
}

/******************************************************************************
 * PWM_BuzzerOn
 * Turn buzzer on at configured frequency
 *****************************************************************************/
void PWM_BuzzerOn(void) {
    // Set 50% duty cycle for buzzer on Generator 2
    PWM0->_2_CMPA = (BUZZER_LOAD - 1) / 2;
}

/******************************************************************************
 * PWM_BuzzerOff
 * Turn buzzer off
 *****************************************************************************/
void PWM_BuzzerOff(void) {
    // Turn off buzzer on Generator 2 (0% duty cycle)
    PWM0->_2_CMPA = BUZZER_LOAD - 1;
}

/******************************************************************************
 * PWM_BuzzerBeep
 * Generate a short beep
 *****************************************************************************/
void PWM_BuzzerBeep(uint16_t duration_ms) {
    PWM_BuzzerOn();
    ES_msDelay(duration_ms);
    PWM_BuzzerOff();
}
