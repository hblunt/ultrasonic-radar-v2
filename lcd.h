#ifndef LCD_H
#define LCD_H

#include <stdint.h>
#include <stdbool.h>

/******************************************************************************
 * LCD Module - SPI Driver for ILI9341 Display
 *
 * Purpose: Low-level SPI driver functions required by LCD_Display library
 *
 * Hardware:
 *   - SSI2 Module on Port D
 *   - PD0: DC (Data/Command) - GPIO output
 *   - PD1: SSI2XDAT1 (MOSI) - SPI data out
 *   - PD2: SSI2Fss (Chip Select) - SPI CS
 *   - PD3: SSI2Clk (Clock) - SPI clock (with pullup)
 *
 * SPI Configuration:
 *   - Freescale SPI Mode 3 (SPO=1, SPH=1)
 *   - 8-bit data frames
 *   - ~10MHz clock rate
 *   - Master mode
 *
 * Functions Required by LCD_Display.lib:
 *   - initSPI() - Initialize SSI2
 *   - spi_Transmit() - Send byte over SPI
 *****************************************************************************/

/******************************************************************************
 * Function: initSPI
 * Description: Initialize SSI2 module for LCD communication
 * Parameters: None
 * Returns: None
 * Note: Required by LCD_Display library
 *****************************************************************************/
void initSPI(void);

/******************************************************************************
 * Function: spi_Transmit
 * Description: Transmit a single byte via SSI2
 * Parameters: dataIn - byte to transmit
 * Returns: None
 * Note: Required by LCD_Display library
 *****************************************************************************/
void spi_Transmit(uint8_t dataIn);

#endif // LCD_H
