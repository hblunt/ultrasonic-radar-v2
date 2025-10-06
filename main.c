#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

#include "TM4C129.h"

#include "system_init.h"
#include "uart.h"
#include "pwm.h"
#include "ultrasonic.h"
#include "adc.h"
#include "lcd.h"
#include "LCD_Display.h"
#include "mode_control.h"
#include "ES.h"

/******************************************************************************
 * Ultrasonic Radar System - Main Program
 *
 * Hardware Setup:
 * - Servo: PF2 (PWM0 Gen1 A)
 * - Buzzer: PF3 (PWM0 Gen1 B)
 * - Ultrasonic Trigger: PL0
 * - Ultrasonic Echo: PL4 (Timer0 CCP0)
 * - Potentiometer: PE3 (ADC0 AIN0)
 * - LCD: SPI on Port D
 * - UART0: PA0/PA1 (115200 baud)
 *
 * Operation:
 * - IDLE mode: Display welcome screen, wait for command
 * - AUTO mode: Sweep servo, measure distance, display radar map
 * - MANUAL mode: Potentiometer controls angle, continuous distance display
 * - CONFIG modes: Set min/max sweep angles
 *****************************************************************************/

int main(void) {
	// Initialize all hardware peripherals
	System_Init();
	UART_Init();
	PWM_Init();
	ADC_Init();
	Ultrasonic_Init();

	// Initialize SPI and LCD
	initSPI();
	initLCD();
	setRotation(2);

	// Test buzzer
	PWM_BuzzerBeep(200);
	ES_msDelay(300);

	// Initialize mode control system
	ModeControl_Init();

	// Main control loop
	while(1) {
		// Check for UART commands
		if (UART_CommandAvailable()) {
			ModeControl_ProcessCommand(UART_GetCommand());
		}

		// Execute current mode logic
		ModeControl_Execute();
	}
}