#ifndef UART_H
#define UART_H

#include <stdint.h>
#include <stdbool.h>

/******************************************************************************
 * UART Module - UART0 on PA0/PA1
 *
 * Purpose: Interrupt-driven UART interface for radar system commands
 *
 * Commands:
 *   'A' - Enter automatic mode
 *   'M' - Enter manual mode
 *   '<' - Set minimum sweep angle
 *   '>' - Set maximum sweep angle
 *   ESC (0x1B) - Exit radar mode, trigger buzzer
 *
 * Hardware:
 *   - UART0 module (on-board USB connection)
 *   - PA0: U0Rx (Pin 33)
 *   - PA1: U0Tx (Pin 34)
 *   - Baud: 115200
 *   - Format: 8N1 (8 data bits, no parity, 1 stop bit)
 *
 * Registers Used:
 *   - RCGCUART: Enable UART0 clock
 *   - RCGCGPIO: Enable GPIOA clock
 *   - UART0_CTL: UART control
 *   - UART0_IBRD/FBRD: Baud rate divisors
 *   - UART0_LCRH: Line control (8N1)
 *   - UART0_IM: Interrupt mask
 *   - UART0_ICR: Interrupt clear
 *****************************************************************************/

// Command definitions
#define CMD_AUTO        'A'
#define CMD_MANUAL      'M'
#define CMD_MIN_ANGLE   '<'
#define CMD_MAX_ANGLE   '>'
#define CMD_ESCAPE      0x1B    // ESC key

/******************************************************************************
 * Function: UART_Init
 * Description: Initialize UART0 for 115200 baud, 8N1, with RX interrupt
 * Parameters: None
 * Returns: None
 *****************************************************************************/
void UART_Init(void);

/******************************************************************************
 * Function: UART_SendChar
 * Description: Transmit a single character (blocking)
 * Parameters: c - character to send
 * Returns: None
 *****************************************************************************/
void UART_SendChar(char c);

/******************************************************************************
 * Function: UART_SendString
 * Description: Transmit a null-terminated string
 * Parameters: str - pointer to string
 * Returns: None
 *****************************************************************************/
void UART_SendString(const char* str);

/******************************************************************************
 * Function: UART_GetCommand
 * Description: Get the most recent command received (non-blocking)
 * Parameters: None
 * Returns: Last command character, or 0 if no new command
 *****************************************************************************/
char UART_GetCommand(void);

/******************************************************************************
 * Function: UART_CommandAvailable
 * Description: Check if a new command has been received
 * Parameters: None
 * Returns: true if command available, false otherwise
 *****************************************************************************/
bool UART_CommandAvailable(void);

#endif // UART_H
