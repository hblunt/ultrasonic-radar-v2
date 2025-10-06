#include "adc.h"
#include "TM4C129.h"

/******************************************************************************
 * Configuration Constants
 *****************************************************************************/

// ADC resolution: 12-bit (0-4095)
#define ADC_MAX_VALUE       4095

// Servo angle range
#define SERVO_MIN_ANGLE     0
#define SERVO_MAX_ANGLE     180

/******************************************************************************
 * ADC_Init
 * Initialize ADC0 Sample Sequencer 3 for potentiometer on PE3 (AIN0)
 *****************************************************************************/
void ADC_Init(void) {
    // 1. Enable clocks
    SYSCTL->RCGCADC |= (1 << 0);      // Enable ADC0 clock
    SYSCTL->RCGCGPIO |= (1 << 4);     // Enable GPIOE clock (bit 4 for Port E)

    // Wait for peripherals to be ready
    while ((SYSCTL->PRADC & (1 << 0)) == 0);
    while ((SYSCTL->PRGPIO & (1 << 4)) == 0);

    // 2. Configure GPIO PE3 for analog input
    GPIOE_AHB->AFSEL &= ~(1 << 3);    // Disable alternate function on PE3
    GPIOE_AHB->DEN &= ~(1 << 3);      // Disable digital function on PE3
    GPIOE_AHB->AMSEL |= (1 << 3);     // Enable analog function on PE3

    // 3. Configure ADC0 Sample Sequencer 3 (SS3)
    ADC0->ACTSS &= ~(1 << 3);         // Disable SS3 during configuration

    // 4. Set trigger source to software (default 0x0000 for SS3)
    ADC0->EMUX &= ~0xF000;            // Clear SS3 trigger bits (bits 15:12)
    // EMUX = 0x0 for SS3 means software trigger

    // 5. Configure input channel for SS3
    ADC0->SSMUX3 = 0x0;               // Use AIN0 (channel 0) for SS3

    // 6. Configure sample control for SS3
    // SSCTL3 bits: IE0 (bit 2) = interrupt enable, END0 (bit 1) = end of sequence
    ADC0->SSCTL3 = 0x6;               // Set IE0=1, END0=1 (0b0110)

    // 7. Enable SS3
    ADC0->ACTSS |= (1 << 3);          // Enable SS3
}

/******************************************************************************
 * ADC_Read
 * Read raw ADC value from potentiometer (polling mode)
 *****************************************************************************/
uint16_t ADC_Read(void) {
    uint16_t result;

    // 1. Clear completion flag for SS3
    ADC0->ISC = (1 << 3);             // Write 1 to clear SS3 interrupt flag

    // 2. Initiate conversion (software trigger)
    ADC0->PSSI = (1 << 3);            // Set SS3 bit to start conversion

    // 3. Wait for conversion to complete
    while ((ADC0->RIS & (1 << 3)) == 0);  // Poll RIS bit 3 (SS3 raw interrupt status)

    // 4. Read result from FIFO
    result = ADC0->SSFIFO3 & 0xFFF;   // Read 12-bit result, mask upper bits

    // 5. Clear completion flag
    ADC0->ISC = (1 << 3);             // Write 1 to clear SS3 interrupt flag

    return result;
}

/******************************************************************************
 * ADC_GetAngle
 * Read potentiometer and convert to servo angle (0-180 degrees)
 *****************************************************************************/
uint16_t ADC_GetAngle(void) {
    uint16_t adc_value = ADC_Read();
    uint16_t angle;

    // Convert ADC value (0-4095) to angle (0-180)
    // angle = (adc_value * 180) / 4095
    angle = (uint16_t)((adc_value * SERVO_MAX_ANGLE) / ADC_MAX_VALUE);

    // Clamp to valid range (safety check)
    if (angle > SERVO_MAX_ANGLE) {
        angle = SERVO_MAX_ANGLE;
    }

    return angle;
}
