# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

This is an **Ultrasonic Radar System** for the 2303ENG Embedded Systems course using the **TM4C1294NCPDT (Tiva C Series)** microcontroller. The system uses a servo motor to rotate an ultrasonic distance sensor, creating a radar map displayed on an external color LCD.

**Target**: TM4C1294NCPDT microcontroller running at 120MHz
**Development Environment**: Keil µVision (ES.uvprojx)
**Programming**: Bare-metal C (register-level programming, no HAL)

## Hardware Components

- **Microcontroller**: TM4C1294NCPDT (120MHz system clock)
- **Servo Motor**: GWS servo (similar to SG90, uses PWM control)
  - Pulse widths: 1ms (-90°) to 2ms (+90°), 1.5ms (0°)
  - Frequency: 50Hz (20ms period)
  - Range: 0° to 180° (project uses ±60° to ±90° range)
- **Ultrasonic Sensor**: SRF05 (HC-SRF04 compatible)
  - Mode 1 operation (separate trigger/echo pins)
  - Trigger: Minimum 10µs pulse
  - Echo: High pulse width proportional to distance
  - Distance formula: d = (c × t) / 2, where c = speed of sound
- **Display**: Color LCD (graphical radar map display)
- **User Interface**: UART/TeraTerm
- **Buzzer**: Piezo buzzer for alerts
- **Potentiometer**: For manual angle control

## System Modes

1. **Automatic Mode** ('A'): Servo continuously sweeps between min/max angles, displays radar map
2. **Manual Mode** ('M'): User controls angle via potentiometer, continuous distance display

**UART Commands** (via TeraTerm):
- `A` - Enter automatic mode
- `M` - Enter manual mode
- `<` - Set minimum sweep angle (default 0°)
- `>` - Set maximum sweep angle (max 180°)
- `<ESC>` - Exit radar mode, emit buzzer beep

## Code Architecture

### Modular Design (Required)
The project MUST use a **modular, multi-file design** with separate modules for each subsystem. Modules should be developed and tested independently before integration.

**Current Modules:**
- `system_init.c/h` - Clock initialization (120MHz via ES library)
- `gpio_control.c/h` - GPIO configuration (placeholder)
- `main.c` - Entry point

**Required Modules** (to be implemented):
- **PWM module** - Servo motor control (50Hz, variable pulse width 1-2ms)
- **Timer module** - Ultrasonic distance measurement (capture echo pulse width)
- **UART module** - User command interface (interrupt-driven)
- **ADC module** - Potentiometer reading for manual mode
- **LCD module** - Display radar map
- **Buzzer module** - Audio alerts (PWM-based tone generation)
- **Ultrasonic module** - SRF05 trigger/echo logic, distance calculation
- **Radar control module** - Mode management, sweep control, data integration

### ES Library
The `ES.h` library provides helper functions:
- `ES_setSystemClk(freq)` - Set system clock (120, 96, 80, 60, 48, 40, 32, 30, 24, 20, 16, 12, 10 MHz)
- `ES_getSystemClk()` - Get current system clock in Hz
- `ES_Serial(uart, format)` - Initialize UART
- `ES_getchar(uart)` / `ES_putchar(uart, c)` - UART I/O
- `ES_Uprintf(uart, format, ...)` - Printf to UART
- `ES_usDelay(us)` / `ES_msDelay(ms)` - Blocking delays

Use ES library functions where appropriate, but implement peripheral drivers at register level for learning objectives.

## Pin/Port Planning

**CRITICAL**: Pin assignments must be carefully planned according to TM4C1294NCPDT datasheet. Limited pins available on headers. Before implementing any module:
1. Identify required GPIO/peripheral pins
2. Consult datasheet (`refs/Register Reference TM4C1294 (2).pdf`) for alternate functions
3. Verify no conflicts with other modules
4. Document pin assignments in module header files

**Always ask the user to verify datasheet details if uncertain about pin/register configuration.**

## Development Requirements

### Mandatory Design Practices
1. **Interrupts**: ALL peripherals MUST use interrupts where feasible (not polling)
2. **Modular Design**: Multi-file compilation with clear module boundaries
3. **Top-Down Design**: Break modules into smaller testable components
4. **Incremental Testing**: Test each module independently before integration
5. **Register-Level Programming**: Direct register manipulation (no HAL abstractions)

### Module Development Workflow
Before implementing any module:
1. Identify module inputs/outputs
2. Create register setup tables (which registers, values, purpose)
3. Define test plan for isolated module verification
4. Draw hardware circuit diagrams (if applicable)
5. Implement and test independently
6. Integrate with main system

### Build System
- **IDE**: Keil µVision
- **Project File**: `ES.uvprojx`
- **Library**: `ES.lib` (precompiled support functions)
- Build within Keil IDE (no command-line build scripts provided)

## Reference Documentation

Located in `refs/` folder:
- `Course Reference_Notes_2025.pdf` - Course lecture notes
- `2303ENG_Project_Requirements_2025.pdf` - Full project specifications
- `Ultrasonic Radar Project Description.pdf` - Detailed radar project description
- `Register Reference TM4C1294 (2).pdf` - **PRIMARY REFERENCE** for all register-level programming
- `SG90 Motor Datasheet.pdf` - Servo motor specifications (use for GWS servo)
- `SRF05-Datasheet.pdf` - Ultrasonic sensor specifications

**Always consult the register reference before implementing peripheral drivers.**

## Important Notes

- **System Clock**: MUST be set to 120MHz (already configured in `system_init.c`)
- **Hardware Availability**: Hardware provided after demonstrating correct waveforms on oscilloscope
- **Calibration Required**: Ultrasonic sensor must be calibrated (distance vs. echo pulse width)
- **Extended Features**: Project requires extensions beyond basic specifications (creative enhancements)
- **Non-Destructive Code**: Always plan to avoid damaging hardware (e.g., servo angle limits)

## Testing Strategy

1. **PWM/Servo**: Verify waveforms on oscilloscope before connecting hardware
2. **Ultrasonic**: Test trigger pulse generation and echo capture independently
3. **UART**: Test command reception and echo before mode logic
4. **ADC**: Verify potentiometer readings in isolation
5. **Integration**: Combine modules incrementally, test at each stage

## Assessment Criteria

Week 12 demonstration evaluates:
- Innovation in design
- System operation vs. specifications
- Understanding of implementation (Q&A)
- Justification of design choices
- Completion of extended features
- Overall system integration

Progress demonstrations in Weeks 9, 10, 11 (1% each).
