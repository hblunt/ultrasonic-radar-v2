#include "uart.h"
#include "TM4C129.h"

// Private variables
static volatile char uart_command = 0;      // Most recent command received
static volatile bool command_available = false;

/******************************************************************************
 * UART_Init
 * Initialize UART0 for 115200 baud, 8N1, RX interrupt enabled
 *****************************************************************************/
void UART_Init(void) {
    // 1. Enable clocks
    SYSCTL->RCGCUART |= (1 << 0);    // Enable UART0 clock
    SYSCTL->RCGCGPIO |= (1 << 0);    // Enable GPIOA clock

    // Wait for peripherals to be ready
    while ((SYSCTL->PRUART & (1 << 0)) == 0);
    while ((SYSCTL->PRGPIO & (1 << 0)) == 0);

    // 2. Disable UART0 during configuration
    UART0->CTL &= ~(1 << 0);         // Clear UARTEN bit

    // 3. Configure baud rate for 115200
    // BRD = BRDI + BRDF = UARTSysClk / (ClkDiv * Baud Rate)
    // BRD = 120,000,000 / (16 * 115200) = 65.104166...
    // BRDI = 65
    // BRDF = 0.104166 * 64 + 0.5 = 7.166... = 7
    UART0->IBRD = 65;                // Integer part
    UART0->FBRD = 7;                 // Fractional part

    // 4. Configure line control for 8N1
    UART0->LCRH = (0x3 << 5);        // 8-bit word length (WLEN = 11)
                                     // No parity, 1 stop bit, FIFOs disabled

    // 5. Configure GPIO PA0 (RX) and PA1 (TX)
    GPIOA_AHB->AFSEL |= (1 << 0) | (1 << 1);     // Enable alternate function
    GPIOA_AHB->PCTL &= ~0x000000FF;              // Clear PMC0 and PMC1
    GPIOA_AHB->PCTL |= 0x00000011;               // PMC0=1 (U0Rx), PMC1=1 (U0Tx)
    GPIOA_AHB->DEN |= (1 << 0) | (1 << 1);       // Digital enable

    // 6. Enable UART0 RX interrupt
    UART0->IM |= (1 << 4);           // Enable RXIM (RX interrupt mask)
    UART0->ICR = 0x7FF;              // Clear all interrupt flags

    // Enable UART0 interrupt in NVIC (Interrupt #5)
    NVIC->ISER[0] |= (1 << 5);

    // 7. Enable UART0
    UART0->CTL |= (1 << 0) | (1 << 8) | (1 << 9);  // Enable UART, TX, RX
}

/******************************************************************************
 * UART_SendChar
 * Transmit a single character (blocking)
 *****************************************************************************/
void UART_SendChar(char c) {
    // Wait until TX FIFO is not full
    while (UART0->FR & (1 << 5));    // Wait while TXFF is set

    UART0->DR = c;                   // Write data to transmit
}

/******************************************************************************
 * UART_SendString
 * Transmit a null-terminated string
 *****************************************************************************/
void UART_SendString(const char* str) {
    while (*str) {
        UART_SendChar(*str++);
    }
}

/******************************************************************************
 * UART_GetCommand
 * Get most recent command (clears command_available flag)
 *****************************************************************************/
char UART_GetCommand(void) {
    command_available = false;
    return uart_command;
}

/******************************************************************************
 * UART_CommandAvailable
 * Check if new command is available
 *****************************************************************************/
bool UART_CommandAvailable(void) {
    return command_available;
}

/******************************************************************************
 * UART0_Handler
 * UART0 RX interrupt handler
 *****************************************************************************/
void UART0_Handler(void) {
    // Check if RX interrupt
    if (UART0->MIS & (1 << 4)) {
        // Read received character
        uart_command = (char)(UART0->DR & 0xFF);
        command_available = true;

        // Clear RX interrupt
        UART0->ICR = (1 << 4);
    }
}
