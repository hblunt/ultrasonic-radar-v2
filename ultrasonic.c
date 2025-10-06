#include "ultrasonic.h"
#include "TM4C129.h"
#include "ES.h"

/******************************************************************************
 * Configuration Constants
 *****************************************************************************/

// System clock: 120MHz
#define SYSTEM_CLOCK_HZ     120000000

// Trigger pulse duration: 10�s minimum (we use 20�s for safety)
#define TRIGGER_PULSE_US    20

// Distance calculation constants
// Time per tick = 1/120MHz = 8.33ns = 0.00833�s
// Distance (cm) = time(�s) / 58
// Distance (cm) = (ticks * 0.00833) / 58 = ticks / 6964
// CALIBRATION: Empirical testing at 23cm measured 51,720 ticks
// TICKS_PER_CM = 51720 / 23 = 2248 ticks/cm
#define TICKS_PER_CM        2248

// Distance (inches) = time(�s) / 148
// Distance (inches) = (ticks * 0.00833) / 148 = ticks / 17765
#define TICKS_PER_INCH      17765

// Maximum valid echo pulse width: 25ms = 25000�s
// In ticks: 25000 / 0.00833 = 3,000,000 ticks
#define MAX_ECHO_TICKS      3000000

/******************************************************************************
 * State Machine
 *****************************************************************************/

typedef enum {
    STATE_IDLE,                 // Ready for new measurement
    STATE_WAITING_RISING,       // Waiting for echo rising edge
    STATE_WAITING_FALLING,      // Waiting for echo falling edge
    STATE_MEASUREMENT_READY     // Distance calculated, ready to read
} UltrasonicState_t;

/******************************************************************************
 * Private Variables
 *****************************************************************************/

static volatile UltrasonicState_t state = STATE_IDLE;
static volatile uint32_t rising_edge_time = 0;
static volatile uint32_t falling_edge_time = 0;
static volatile uint32_t pulse_width_ticks = 0;
static volatile uint16_t distance_cm = 0;

/******************************************************************************
 * Ultrasonic_Init
 * Initialize GPIO for trigger, Timer0A for echo input capture
 *****************************************************************************/
void Ultrasonic_Init(void) {
    // 1. Enable clocks
    SYSCTL->RCGCTIMER |= (1 << 0);     // Enable Timer0 clock
    SYSCTL->RCGCGPIO |= (1 << 10);     // Enable GPIOL clock (bit 10 for Port L)

    // Wait for peripherals to be ready
    while ((SYSCTL->PRTIMER & (1 << 0)) == 0);
    while ((SYSCTL->PRGPIO & (1 << 10)) == 0);  // Wait for Port L

    // 2. Configure GPIO PL0 (Trigger) - Standard GPIO output
    GPIOL->DIR |= (1 << 0);            // PL0 as output
    GPIOL->AFSEL &= ~(1 << 0);         // Disable alternate function on PL0 (use as GPIO)
    GPIOL->PCTL &= ~0x0000000F;        // Clear PMC0 bits (GPIO function)
    GPIOL->DEN |= (1 << 0);            // Digital enable PL0
    GPIOL->DATA &= ~(1 << 0);          // Initialize trigger low

    // 3. Configure GPIO PL4 (Echo) - Timer0A input capture (T0CCP0)
    GPIOL->DIR &= ~(1 << 4);           // PL4 as input
    GPIOL->AFSEL |= (1 << 4);          // Enable alternate function on PL4
    GPIOL->PCTL &= ~0x000F0000;        // Clear PMC4 bits
    GPIOL->PCTL |= 0x00030000;         // PMC4 = 3 for T0CCP0
    GPIOL->DEN |= (1 << 4);            // Digital enable PL4

    // 4. Disable Timer0A during configuration
    TIMER0->CTL = 0;                   // Disable timer

    // 5. Configure Timer0A for 16-bit mode
    TIMER0->CFG = 0x4;                 // 16-bit timer configuration

    // 6. Configure Timer0A Mode Register (TAMR)
    // - TAAMS = 0 (capture mode, not PWM)
    // - TACMR = 1 (edge-time mode)
    // - TAMR = 0x3 (capture mode)
    TIMER0->TAMR = (1 << 2) | (0x3 << 0);   // TACMR=1, TAMR=3

    // 7. Set Timer0A to free-running (max count for 16-bit)
    TIMER0->TAILR = 0xFFFF;            // Maximum 16-bit value

    // 9. Configure Timer0A interrupts
    TIMER0->IMR = (1 << 2);            // Enable CAEIM (capture mode event interrupt)
    TIMER0->ICR = 0xFF;                // Clear all flags

    // 10. Enable Timer0A interrupt in NVIC (interrupt #19)
    NVIC->ISER[0] |= (1 << 19);        // Enable interrupt 19 in ISER[0]

    // 11. Enable Timer0A with both-edges capture
    TIMER0->CTL = (0x3 << 2) | (1 << 0);  // TAEVENT=3 (both edges), TAEN=1

    // Initialize state machine
    state = STATE_IDLE;
}

/******************************************************************************
 * Ultrasonic_Trigger
 * Send 10�s trigger pulse to start measurement
 *****************************************************************************/
void Ultrasonic_Trigger(void) {
    // Reset state machine
    state = STATE_WAITING_RISING;
    pulse_width_ticks = 0;
    distance_cm = 0;

    // Send 10µs trigger pulse
    GPIOL->DATA |= (1 << 0);           // Trigger high
    ES_usDelay(TRIGGER_PULSE_US);      // Wait 20µs
    GPIOL->DATA &= ~(1 << 0);          // Trigger low
}

/******************************************************************************
 * Ultrasonic_IsReady
 * Check if measurement is complete
 *****************************************************************************/
bool Ultrasonic_IsReady(void) {
    return (state == STATE_MEASUREMENT_READY);
}

/******************************************************************************
 * Ultrasonic_GetDistanceCM
 * Get measured distance in centimeters
 *****************************************************************************/
uint16_t Ultrasonic_GetDistanceCM(void) {
    if (state == STATE_MEASUREMENT_READY) {
        // Mark as read (return to idle)
        state = STATE_IDLE;
        return distance_cm;
    }
    return 0;  // No valid measurement
}

/******************************************************************************
 * Ultrasonic_GetDistanceInches
 * Get measured distance in inches
 *****************************************************************************/
uint16_t Ultrasonic_GetDistanceInches(void) {
    if (state == STATE_MEASUREMENT_READY) {
        uint16_t inches = (uint16_t)(pulse_width_ticks / TICKS_PER_INCH);
        state = STATE_IDLE;
        return inches;
    }
    return 0;  // No valid measurement
}

/******************************************************************************
 * TIMER0A_Handler
 * Timer0A interrupt handler for echo pulse capture
 *****************************************************************************/
void TIMER0A_Handler(void) {
    // Check if capture mode event interrupt occurred
    if (TIMER0->RIS & (1 << 2)) {  // CAERIS bit
        // Read captured timestamp from TAR register
        uint32_t captured_time = TIMER0->TAR;

        // State machine
        switch (state) {
            case STATE_WAITING_RISING:
                // First edge - rising edge
                rising_edge_time = captured_time;
                state = STATE_WAITING_FALLING;
                break;

            case STATE_WAITING_FALLING:
                // Falling edge detected - echo pulse end
                falling_edge_time = captured_time;

                // Calculate pulse width (16-bit timer counting DOWN)
                // Timer counts DOWN from 65535 to 0, then reloads
                // Rising edge happens first (at higher value)
                // Falling edge happens later (at lower value)

                if (rising_edge_time > falling_edge_time) {
                    // Normal case: no wrap, rising > falling
                    pulse_width_ticks = rising_edge_time - falling_edge_time;
                } else {
                    // Timer wrapped between edges (falling > rising)
                    // Time = (rising down to 0) + (65535 down to falling)
                    pulse_width_ticks = rising_edge_time + (0xFFFF - falling_edge_time);
                }

                // Validate pulse width (must be < 25ms)
                if (pulse_width_ticks < MAX_ECHO_TICKS) {
                    // Calculate distance in cm
                    distance_cm = (uint16_t)(pulse_width_ticks / TICKS_PER_CM);
                    state = STATE_MEASUREMENT_READY;
                } else {
                    // Invalid measurement (too long, likely error)
                    distance_cm = 0;
                    state = STATE_IDLE;
                }
                break;

            default:
                // Unexpected edge, reset state machine
                state = STATE_IDLE;
                break;
        }

        // Clear interrupt flag
        TIMER0->ICR = (1 << 2);  // Write 1 to CAECINT
    }
}
