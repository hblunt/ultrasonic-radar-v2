#include "lcd.h"
#include "TM4C129.h"

/******************************************************************************
 * Configuration Constants
 *****************************************************************************/

// System clock: 120MHz
#define SYSTEM_CLOCK_HZ     120000000

// Target SPI clock: 10MHz
// SSI Clock = SysClk / (CPSDVSR * (1 + SCR))
// 10MHz = 120MHz / (CPSDVSR * (1 + SCR))
// Using CPSDVSR = 12, SCR = 0: 120MHz / (12 * 1) = 10MHz
#define SPI_CLOCK_DIVISOR   12
#define SPI_SCR             0

/******************************************************************************
 * initSPI
 * Initialize SSI2 module for ILI9341 LCD communication
 *****************************************************************************/
void initSPI(void) {
    // 1. Enable clocks
    SYSCTL->RCGCSSI |= (1 << 2);      // Enable SSI2 clock
    SYSCTL->RCGCGPIO |= (1 << 3);     // Enable GPIOD clock (bit 3 for Port D)

    // Wait for peripherals to be ready
    while ((SYSCTL->PRSSI & (1 << 2)) == 0);
    while ((SYSCTL->PRGPIO & (1 << 3)) == 0);

    // 2. Configure GPIO Port D pins
    // PD0: DC (Data/Command) - GPIO output
    // PD1: SSI2XDAT1 (MOSI) - alternate function
    // PD2: SSI2Fss (CS) - alternate function
    // PD3: SSI2Clk (Clock) - alternate function

    // Set alternate function for PD1, PD2, PD3 (SSI2)
    GPIOD_AHB->AFSEL &= ~(1 << 0);     // PD0 as GPIO (not alternate function)
    GPIOD_AHB->AFSEL |= (1 << 1) | (1 << 2) | (1 << 3);  // PD1/PD2/PD3 alternate function

    // Configure PCTL for SSI2 (try PMC = 15 for SSI2 function)
    GPIOD_AHB->PCTL &= ~0x0000FFFF;    // Clear PMC0-3
    GPIOD_AHB->PCTL |= 0x0000FFF0;     // PD1=15, PD2=15, PD3=15 (SSI2), PD0=0 (GPIO)

    // Set direction - PD0 is GPIO output, others controlled by SSI peripheral
    GPIOD_AHB->DIR |= (1 << 0);        // PD0 output (DC)
    // Note: Don't set DIR for SSI pins - peripheral controls them

    // Enable pullup on PD3 (CLK) as per requirements
    GPIOD_AHB->PUR |= (1 << 3);

    // Digital enable for all pins
    GPIOD_AHB->DEN |= (1 << 0) | (1 << 1) | (1 << 2) | (1 << 3);

    // Initialize DC pin low (command mode)
    GPIOD_AHB->DATA &= ~(1 << 0);

    // 3. Configure SSI2
    // Disable SSI2 during configuration
    SSI2->CR1 = 0;

    // Set clock source to system clock
    SSI2->CC = 0x0;  // Use system clock

    // Configure clock prescaler
    // CPSDVSR must be even number from 2 to 254
    SSI2->CPSR = SPI_CLOCK_DIVISOR;

    // Configure SSI2 Control Register 0 (CR0)
    // SCR = 0 (bits 15:8)
    // SPH = 1 (bit 7) - Data captured on second clock edge
    // SPO = 1 (bit 6) - Clock idle high (SPI Mode 3)
    // FRF = 0 (bits 5:4) - Freescale SPI format
    // DSS = 7 (bits 3:0) - 8-bit data (DSS = data_bits - 1)
    SSI2->CR0 = (SPI_SCR << 8) | (1 << 7) | (1 << 6) | (0x7);

    // Configure SSI2 Control Register 1 (CR1)
    // SOD = 0 (bit 3) - Normal output
    // MS = 0 (bit 2) - Master mode
    // SSE = 1 (bit 1) - Enable SSI
    // LBM = 0 (bit 0) - Normal mode (not loopback)
    SSI2->CR1 = (1 << 1);  // Enable SSI2 in master mode
}

/******************************************************************************
 * spi_Transmit
 * Transmit a single byte via SSI2
 *****************************************************************************/
void spi_Transmit(uint8_t dataIn) {
    // Wait while transmit FIFO is full
    while ((SSI2->SR & (1 << 1)) == 0);  // TNF (Transmit FIFO Not Full) = bit 1

    // Write data to data register
    SSI2->DR = dataIn;

    // Wait for transmission to complete (BSY flag clear)
    while (SSI2->SR & (1 << 4));  // BSY (Busy) = bit 4
}
