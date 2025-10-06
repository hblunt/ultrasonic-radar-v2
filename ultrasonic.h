#ifndef ULTRASONIC_H
#define ULTRASONIC_H

#include <stdint.h>
#include <stdbool.h>

/******************************************************************************
 * Ultrasonic Module - SRF05 Distance Sensor
 *
 * Purpose: Measure distance using ultrasonic sensor with Timer0A input capture
 *
 * Hardware:
 *   - Trigger: PL0 (Pin 81) - GPIO output
 *   - Echo: PL4 (Pin 85) - T0CCP0 (Timer0A input capture)
 *
 * SRF05 Operation (Mode 1):
 *   - Trigger pulse: Minimum 10�s high pulse
 *   - Echo pulse: 100�s to 25ms (proportional to distance)
 *   - Distance formula: distance(cm) = echo_time(�s) / 58
 *   - Max update rate: 20Hz (50ms between triggers)
 *
 * Timer0A Configuration:
 *   - 32-bit timer in Edge-Time capture mode
 *   - Captures both rising and falling edges
 *   - Interrupt-driven state machine
 *   - System clock: 120MHz (8.33ns per tick)
 *
 * Usage:
 *   1. Call Ultrasonic_Init() once at startup
 *   2. Call Ultrasonic_Trigger() to start measurement
 *   3. Wait for measurement completion (check Ultrasonic_IsReady())
 *   4. Read distance with Ultrasonic_GetDistanceCM()
 *   5. Wait at least 50ms before next trigger
 *****************************************************************************/

/******************************************************************************
 * Function: Ultrasonic_Init
 * Description: Initialize ultrasonic sensor (GPIO + Timer0A input capture)
 * Parameters: None
 * Returns: None
 *****************************************************************************/
void Ultrasonic_Init(void);

/******************************************************************************
 * Function: Ultrasonic_Trigger
 * Description: Send 10�s trigger pulse to start distance measurement
 * Parameters: None
 * Returns: None
 * Note: Wait at least 50ms between consecutive triggers
 *****************************************************************************/
void Ultrasonic_Trigger(void);

/******************************************************************************
 * Function: Ultrasonic_IsReady
 * Description: Check if distance measurement is complete
 * Parameters: None
 * Returns: true if measurement ready, false if still measuring
 *****************************************************************************/
bool Ultrasonic_IsReady(void);

/******************************************************************************
 * Function: Ultrasonic_GetDistanceCM
 * Description: Get last measured distance in centimeters
 * Parameters: None
 * Returns: Distance in cm (0-400cm range typical)
 * Note: Returns 0 if no valid measurement available
 *****************************************************************************/
uint16_t Ultrasonic_GetDistanceCM(void);

/******************************************************************************
 * Function: Ultrasonic_GetDistanceInches
 * Description: Get last measured distance in inches
 * Parameters: None
 * Returns: Distance in inches
 * Note: Returns 0 if no valid measurement available
 *****************************************************************************/
uint16_t Ultrasonic_GetDistanceInches(void);

#endif // ULTRASONIC_H
