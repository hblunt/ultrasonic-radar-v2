#ifndef ADC_H
#define ADC_H

#include <stdint.h>
#include <stdbool.h>

/******************************************************************************
 * ADC Module - Potentiometer Reading
 *
 * Purpose: Read potentiometer value for manual servo angle control
 *
 * Hardware:
 *   - ADC0 Module, Sample Sequencer 3 (SS3)
 *   - Channel: AIN0 (PE3, Pin 12)
 *   - Potentiometer: 0-3.3V range
 *   - Resolution: 12-bit (0-4095)
 *
 * Operation:
 *   - Software-triggered single conversion
 *   - Polling-based (no interrupts)
 *   - Conversion time: ~16-20µs
 *
 * Usage:
 *   1. Call ADC_Init() once at startup
 *   2. Call ADC_Read() to get raw ADC value (0-4095)
 *   3. Call ADC_GetAngle() to get servo angle (0-180°)
 *****************************************************************************/

/******************************************************************************
 * Function: ADC_Init
 * Description: Initialize ADC0 with Sample Sequencer 3 for potentiometer
 * Parameters: None
 * Returns: None
 *****************************************************************************/
void ADC_Init(void);

/******************************************************************************
 * Function: ADC_Read
 * Description: Read raw ADC value from potentiometer
 * Parameters: None
 * Returns: 12-bit ADC value (0-4095)
 *****************************************************************************/
uint16_t ADC_Read(void);

/******************************************************************************
 * Function: ADC_GetAngle
 * Description: Read potentiometer and convert to servo angle
 * Parameters: None
 * Returns: Servo angle in degrees (0-180)
 *****************************************************************************/
uint16_t ADC_GetAngle(void);

#endif // ADC_H
