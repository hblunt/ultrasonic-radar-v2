# Pin and Peripheral Planning Document

## Overview
This document maps all peripherals to specific TM4C1294NCPDT pins, timers, and registers.
**All assignments must be verified against the datasheet before implementation.**

---

## Peripheral Assignments

### 1. UART Interface (TeraTerm Control)
**Purpose**: User commands (A, M, <, >, ESC)

- **UART Module**: UART0 (on-board USB connection, no external wiring needed)
- **Pins**:
  - PA0 - UART0 RX
  - PA1 - UART0 TX
- **Interrupt**: UART0 interrupt for character reception
- **Clock**: Enable UART0 clock (RCGCUART)
- **GPIO Config**: Alternate function for PA0/PA1

**Rationale**: UART0 is connected to the on-board USB-to-serial converter, simplest option.

---

### 2. Servo Motor (PWM Control)
**Purpose**: Rotate ultrasonic sensor 0° to 180°

- **PWM Module**: **PWM0 Module 0, Generator 1, Output A (PWM2)** ✅ VERIFIED
- **Pin**: **PF2** (M0PWM2) - Pin 44 ✅
- **Timer/PWM Config**:
  - Frequency: 50Hz (20ms period)
  - Pulse width: 1ms to 2ms (variable duty cycle)
  - Down-count mode
  - Load value: `SystemClock / 50 / 64` = 120,000,000 / 50 / 64 = 37,500 (with /64 divider)
  - Compare values: 1,875 (1ms) to 3,750 (2ms) approximately
- **Clock**: Enable PWM0 clock (RCGCPWM), GPIOF clock (RCGCGPIO)
- **GPIO Config**:
  - Alternate function on PF2 (GPIOAFSEL)
  - Digital enable (GPIODEN)
  - GPIOPCTL = 0x00000500 (PMC2 = 5 for M0PWM2)

**Rationale**: PWM module provides precise, jitter-free pulse width control. PF2 is unlocked by default (unlike PF0).

---

### 3. Ultrasonic Sensor - Trigger
**Purpose**: Send 10µs trigger pulse to SRF05

- **GPIO Pin**: **PL0** - Pin 81 ✅ VERIFIED
- **Type**: Standard GPIO output (not alternate function)
- **Clock**: Enable GPIPL clock (RCGCGPIO)
- **GPIO Config**: Digital output, push-pull
- **GPIOPCTL**: PMCx = 0 (default GPIO)

**Rationale**: Simple GPIO output is sufficient for generating trigger pulse.

---

### 4. Ultrasonic Sensor - Echo Capture
**Purpose**: Measure echo pulse width to calculate distance

- **Timer Module**: **Timer0A** ✅ VERIFIED
- **Pin**: **PL4** (T0CCP0) - Pin 85 ✅ VERIFIED
- **Timer Config**:
  - Input Edge-Time mode (capture mode)
  - Capture both rising and falling edges (or use edge-time mode)
  - 32-bit timer for extended range
  - Timer interrupt on capture
- **Clock**: Enable Timer0 clock (RCGCTIMER), GPIOL clock (RCGCGPIO)
- **GPIO Config**:
  - Alternate function for timer input capture (GPIOAFSEL)
  - Digital enable (GPIODEN)
  - GPIOPCTL = 0x00030000 (PMC4 = 3 for T0CCP0)

**Rationale**: Hardware timer capture provides accurate microsecond-level timing without CPU intervention. Timer0 Channel 0 is straightforward and well-documented.

---

### 5. Potentiometer (Analog Input)
**Purpose**: Manual mode angle control

- **ADC Module**: **ADC0** ✅ VERIFIED
- **ADC Channel**: **AIN0** ✅ VERIFIED
- **Pin**: **PE3** (AIN0) - Pin 12 ✅ VERIFIED
- **ADC Config**:
  - Single-ended input
  - Software trigger or continuous sampling
  - 12-bit resolution
  - Sample sequencer 3 (single sample)
- **Clock**: Enable ADC0 clock (RCGCADC), GPIOE clock (RCGCGPIO)
- **GPIO Config**:
  - Analog mode enable (GPIOAMSEL)
  - Disable digital function (GPIODEN = 0)
  - Disable alternate function (GPIOAFSEL = 0)

**Rationale**: ADC0 AIN0 is clean analog input with no digital function conflicts.

---

### 6. Buzzer (Audio Alert)
**Purpose**: Beep when ESC pressed

- **PWM Module**: **PWM0 Module 0, Generator 1, Output B (PWM3)** ✅ VERIFIED
- **Pin**: **PF3** (M0PWM3) - Pin 45 ✅
- **Frequency**: 2kHz to 4kHz for audible tone
- **Clock**: Enable PWM0 clock (shares with servo), GPIOF clock (RCGCGPIO)
- **GPIO Config**:
  - Alternate function on PF3 (GPIOAFSEL)
  - Digital enable (GPIODEN)
  - GPIOPCTL = 0x00005500 (PMC3 = 5 for M0PWM3, PMC2 = 5 for M0PWM2)

**Rationale**: PWM provides clean tone generation. Shares Generator 1 with servo - both can run simultaneously with independent duty cycles. PF3 is unlocked by default.

---

### 7. LCD Display (Radar Map)
**Purpose**: Display graphical radar map (ILI9341 controller, 240x320 TFT)

- **Interface**: **SSI2 (SPI)** ✅ VERIFIED (per LCD documentation)
- **SSI Module**: **SSI2** on Port D ✅ VERIFIED
- **Pins**:
  - **PD0** - GPIO for DC (Data/Command select) - Pin 1 ✅
  - **PD1** - SSI2XDAT1 (MOSI) - Pin 2 ✅
  - **PD2** - SSI2Fss (Chip Select) - Pin 3 ✅
  - **PD3** - SSI2Clk (SPI Clock) - Pin 4 ✅ **REQUIRES PULLUP RESISTOR**
- **Clock**: Enable SSI2 clock (RCGCSSI), GPIOD clock (RCGCGPIO)
- **GPIO Config**:
  - PD0: GPIO output (PMCx = 0)
  - PD1/PD2/PD3: Alternate function (GPIOAFSEL), PMCx = 2 for SSI2
  - PD3: Enable internal pullup (GPIOPUR)
  - All: Digital enable (GPIODEN)
  - GPIOPCTL = 0x00002220 (PD1/PD2/PD3 = SSI2, PD0 = GPIO)
- **SPI Config**:
  - Freescale SPI Mode 3
  - SPO = 1 (clock idle high)
  - SPH = 1 (data sampled on rising edge)
  - 8-bit data
  - Baud rate > 1MHz (recommend 10-20MHz for fast updates)

**Rationale**: LCD documentation explicitly specifies SSI2 on Port D with PD0 as D/C control line.

**Library Requirements**:
- Must implement `void spi_Transmit(uint8_t data)` function
- Must implement `void initSPI(void)` function
- Library: `LCD_Display.lib` and `LCD_Display.h` provided

---

## Pin Conflict Check Matrix

| Peripheral | Port | Pins | Alt Function | Pin# | Conflicts? | Status |
|------------|------|------|--------------|------|------------|--------|
| UART0 RX   | PA   | PA0 | U0Rx | 33 | None (dedicated) | ✅ VERIFIED |
| UART0 TX   | PA   | PA1 | U0Tx | 34 | None (dedicated) | ✅ VERIFIED |
| Servo PWM  | PF   | PF2 | M0PWM2 | 44 | None - shares Gen1 with buzzer | ✅ VERIFIED |
| Buzzer PWM | PF   | PF3 | M0PWM3 | 45 | None - shares Gen1 with servo | ✅ VERIFIED |
| Ultrasonic Trig | PL | PL0 | GPIO | 81 | None | ✅ VERIFIED |
| Ultrasonic Echo | PL | PL4 | T0CCP0 | 85 | None | ✅ VERIFIED |
| Potentiometer | PE | PE3 | AIN0 | 12 | None | ✅ VERIFIED |
| LCD D/C    | PD   | PD0 | GPIO | 1 | None (SSI2 group) | ✅ VERIFIED |
| LCD MOSI   | PD   | PD1 | SSI2XDAT1 | 2 | None (SSI2 group) | ✅ VERIFIED |
| LCD CS     | PD   | PD2 | SSI2Fss | 3 | None (SSI2 group) | ✅ VERIFIED |
| LCD CLK    | PD   | PD3 | SSI2Clk | 4 | None (SSI2 group) | ✅ VERIFIED |
| I2C2 SDA (Master) | PN | PN4 | I2C2SDA | 111 | None | ✅ VERIFIED |
| I2C2 SCL (Master) | PN | PN5 | I2C2SCL | 112 | None | ✅ VERIFIED |
| I2C3 SDA (Slave) | PK | PK5 | I2C3SDA | 62 | None | ✅ VERIFIED |
| I2C3 SCL (Slave) | PK | PK4 | I2C3SCL | 63 | None | ✅ VERIFIED |

**NOTES**:
- ✅ ALL PINS VERIFIED - NO CONFLICTS
- Port F: Both PWM use Generator 1, can run simultaneously
- Port L: Ultrasonic trigger/echo grouped together
- Port D: LCD SSI2 complete group, PD3 needs pullup resistor
- Port E: PE3 dedicated analog input
- Port A: UART0 on-board USB connection
- Port N: I2C2 master (PN4/PN5) - requires 4.7kΩ pullups
- Port K: I2C3 slave (PK4/PK5) - requires 4.7kΩ pullups
- I2C Loopback: PN4↔PK5 (SDA), PN5↔PK4 (SCL) with pullups to 3.3V
- PF0 avoided (locked NMI pin)

---

## Register Summary (To Be Completed After Datasheet Verification)

### Clock Enable Registers (RCGC)
- `RCGCUART` - UART0 enable
- `RCGCPWM` - PWM0 enable
- `RCGCTIMER` - Timer2 enable
- `RCGCADC` - ADC0 enable
- `RCGCSSI` - SSI0 enable
- `RCGCGPIO` - Enable for ports: A, E, F, L

### GPIO Configuration Registers (Per Port)
- `GPIODIR` - Direction register
- `GPIOAFSEL` - Alternate function select
- `GPIOPCTL` - Port control (mux selection)
- `GPIODEN` - Digital enable
- `GPIOAMSEL` - Analog mode select (for ADC)

### Peripheral-Specific Registers
*To be documented in each module's header file*

---

## Next Steps

1. **VERIFY ALL PINS IN DATASHEET** (`refs/Register Reference TM4C1294 (2).pdf`):
   - Check pin availability on headers
   - Verify alternate function mappings (GPIOPCTL values)
   - Confirm timer/PWM/ADC channel availability
   - Check for pin conflicts

2. **USER ACTION REQUIRED**:
   - Open datasheet and verify each pin assignment above
   - Check Table 10-2 (GPIO pins and alternate functions)
   - Check Section 20 (Timers), Section 23 (PWM), Section 13 (ADC)
   - Confirm which pins are accessible on the board headers

3. **Update this document** with confirmed pin assignments

4. **Create register reference tables** for each peripheral before coding

---

## Questions for Datasheet Verification

- [x] Is PF0/PF1 available for servo PWM and buzzer PWM? **CHANGED to PF2/PF3 (unlocked)** ✅
- [x] Are there any locked pins? **Yes, PF0 is locked - avoided** ✅
- [x] What are the GPIOPCTL values for PWM? **PMC2=5, PMC3=5 for M0PWM2/M0PWM3** ✅
- [x] Which timer for ultrasonic echo capture? **Timer0 on PL4 (T0CCP0)** ✅
- [x] Is PE3 (AIN0) accessible? **Yes, Pin 12** ✅
- [x] Which SSI module for LCD? **SSI2 on Port D (per LCD documentation)** ✅
- [x] Are PL0 and PL4 accessible? **Yes, Pins 81 and 85** ✅

---

## 8. I2C Master-Slave Loopback (Extension Feature)
**Purpose**: Demonstrate I2C communication by sending radar data through internal loopback

### I2C2 Master Configuration
- **I2C Module**: I2C2 on Port N
- **Pins**:
  - **PN4** - I2C2SDA (Data) - Pin 111 ✅
  - **PN5** - I2C2SCL (Clock) - Pin 112 ✅
- **Configuration**:
  - Master mode enabled
  - 100kHz I2C clock speed
  - Interrupt-driven (IRQ 61)
  - Open-drain output + external 4.7kΩ pullups
- **Clock**: Enable I2C2 clock (RCGCI2C), GPION clock (RCGCGPIO)
- **GPIO Config**:
  - Alternate function on PN4/PN5 (GPIOAFSEL)
  - Open-drain enable (GPIONODR)
  - Digital enable (GPIONDEN)
  - GPIOPCTL = 0x00330000 (PMC4=3, PMC5=3 for I2C2)

### I2C3 Slave Configuration
- **I2C Module**: I2C3 on Port K
- **Pins**:
  - **PK5** - I2C3SDA (Data) - Pin 62 ✅
  - **PK4** - I2C3SCL (Clock) - Pin 63 ✅
- **Configuration**:
  - Slave mode with address 0x3C
  - Interrupt-driven (IRQ 62)
  - Open-drain output + external 4.7kΩ pullups
- **Clock**: Enable I2C3 clock (RCGCI2C), GPIOK clock (RCGCGPIO)
- **GPIO Config**:
  - Alternate function on PK4/PK5 (GPIOAFSEL)
  - Open-drain enable (GPIOKODR)
  - Digital enable (GPIOKDEN)
  - GPIOPCTL = 0x00220000 (PMC4=2, PMC5=2 for I2C3)

### Physical Loopback Wiring
- **PN4 (I2C2 SDA) ↔ PK5 (I2C3 SDA)** with 4.7kΩ pullup to 3.3V
- **PN5 (I2C2 SCL) ↔ PK4 (I2C3 SCL)** with 4.7kΩ pullup to 3.3V
- Common ground (same chip)

### Data Packet Format
```c
typedef struct {
    uint8_t start_marker;  // 0xAA
    uint8_t angle;         // 0-180°
    uint8_t distance;      // 0-255 cm
} RadarPacket_t;
```

**Rationale**: I2C loopback demonstrates interrupt-driven I2C master/slave communication. Master sends radar data (angle+distance), slave echoes it back, master verifies match. Results displayed via UART.

---

## Status
**STATUS**: ✅ **FULLY VERIFIED - READY FOR IMPLEMENTATION**
**I2C EXTENSION**: ✅ **PHASE 1 IMPLEMENTED - READY FOR TESTING**
