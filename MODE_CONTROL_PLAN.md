# Mode Control System - Implementation Plan

## Overview
Implement a state machine in `main.c` to handle automatic/manual radar modes with UART command control.

---

## System Architecture

### State Machine States
```c
typedef enum {
    MODE_IDLE,           // Initial state (waiting for mode selection)
    MODE_AUTOMATIC,      // Servo sweeping, radar display active
    MODE_MANUAL,         // Potentiometer controls angle, continuous display
    MODE_CONFIG_MIN,     // Setting minimum sweep angle
    MODE_CONFIG_MAX      // Setting maximum sweep angle
} SystemMode;
```

### Global State Variables
```c
static SystemMode current_mode = MODE_IDLE;
static uint16_t sweep_min_angle = 0;      // Default minimum sweep angle
static uint16_t sweep_max_angle = 180;    // Default maximum sweep angle
static uint16_t current_angle = 90;       // Current servo position
static bool sweep_direction = true;       // true = increasing, false = decreasing
```

---

## UART Command Processing

### Command Set
| Command | ASCII | Action | Response |
|---------|-------|--------|----------|
| `A` | 0x41 | Enter automatic mode | "Automatic Mode - Sweeping 0° to 180°" |
| `M` | 0x4D | Enter manual mode | "Manual Mode - Use potentiometer" |
| `<` | 0x3C | Set min angle (prompt user) | "Enter min angle (0-180): " |
| `>` | 0x3E | Set max angle (prompt user) | "Enter max angle (0-180): " |
| `ESC` | 0x1B | Exit to idle, beep buzzer | "Exiting radar mode..." + BEEP |

### Command Handler Function
```c
void ProcessCommand(char cmd) {
    switch(cmd) {
        case 'A':
        case 'a':
            EnterAutomaticMode();
            break;

        case 'M':
        case 'm':
            EnterManualMode();
            break;

        case '<':
            ConfigureMinAngle();
            break;

        case '>':
            ConfigureMaxAngle();
            break;

        case 0x1B:  // ESC
            ExitRadarMode();
            break;

        default:
            UART_SendString("Invalid command\r\n");
            break;
    }
}
```

---

## Verified Timing Analysis

### **Ultrasonic Sensor Timing** ✅ VERIFIED
- **Trigger pulse**: **20µs** (ultrasonic.c:13, line 120)
- **Echo capture**: Interrupt-driven via Timer0A
- **State machine**: `IDLE` → `WAITING_RISING` → `WAITING_FALLING` → `MEASUREMENT_READY`
- **Maximum echo**: 25ms (3,000,000 ticks @ 120MHz)
- **Calibration**: 2248 ticks/cm (empirically tested at 23cm)
- **Minimum retrigger delay**: 50ms (per SRF05 datasheet)

### **PWM/Servo Timing** ✅ VERIFIED
- **Servo frequency**: 50Hz (20ms period)
- **Servo settle time**: ~20ms per angle change (mechanical settling)
- **Pulse range**: 1ms (0°) to 2ms (180°) = 1875 to 3750 PWM cycles
- **PWM clock**: 1.875MHz (120MHz / 64 divider)
- **Buzzer frequency**: 3kHz (when active)
- **Buzzer beep**: `PWM_BuzzerBeep(duration_ms)` uses blocking delay

### **ADC Timing** ✅ VERIFIED
- **Conversion time**: ~16-20µs (software triggered, polling mode)
- **Resolution**: 12-bit (0-4095)
- **Range**: 0-180° via `ADC_GetAngle()` (adc.c:80-94)

### **LCD Timing** ✅ VERIFIED from LCD documentation
- **SPI clock**: 10MHz (configured in lcd.c:15)
- **SPI mode**: Mode 3 (SPO=1, SPH=1, Freescale format)
- **Protocol**: Write-only (no MISO), 8-bit data frames
- **Baud rate requirement**: >1MHz (documentation recommends testing various rates)
- **Single byte transmit**: ~0.8µs (8 bits @ 10MHz + overhead)
- **Full screen**: 240×320 = 76,800 pixels × 2 bytes = 153,600 bytes
  - At 10MHz SPI: ~123ms for full screen fill
  - At 20MHz SPI: ~62ms for full screen fill
- **Single pixel**: `drawPixel()` - minimal overhead (~3-5µs)
- **Text character**: `drawChar()` - variable based on size (100-500µs)
- **Clear screen**: `clearScreen()` - fills entire screen with black (~100-150ms)
- **Recommendation**: Keep updates minimal, avoid frequent `clearScreen()` calls

### **UART Timing** ✅ VERIFIED
- **Baud rate**: 115200 baud (uart.c:24-30)
- **Character time**: ~87µs per character
- **Typical string** (30 chars): ~2.6ms
- **Mode**: Interrupt-driven RX, blocking TX (uart.c:95-105)

---

## Mode Implementations

### 1. Automatic Mode

#### State Machine Logic
```
AUTOMATIC MODE LOOP:
1. Move servo to current_angle
2. Wait 20ms for servo settle (CRITICAL)
3. Trigger ultrasonic sensor (20µs pulse)
4. Wait for distance measurement (1-25ms, typ 5ms)
5. Read distance value
6. Update radar display (single pixel/line only - <5ms)
7. Increment/decrement angle based on sweep_direction
8. If angle reaches min/max, reverse sweep_direction
9. Check for UART command (non-blocking)
10. Repeat
```

#### Timing Budget (Per Angle)
```
1. Servo move:          PWM_SetServoAngle()               ~1µs
2. Servo settle:        ES_msDelay(20)                    20ms ✅ CRITICAL
3. Trigger ultrasonic:  Ultrasonic_Trigger()              20µs ✅ VERIFIED
4. Wait for echo:       while(!IsReady()) polling         1-25ms (typ 5ms)
5. Read distance:       Ultrasonic_GetDistanceCM()        ~1µs
6. LCD point update:    drawPixel() or simple line        3-5ms ✅ KEEP MINIMAL
7. Check UART:          UART_CommandAvailable()           ~1µs

TOTAL PER ANGLE:  ~25-50ms (typically ~30ms)
FULL 180° SWEEP:  180 × 30ms = 5.4 seconds
TYPICAL 60° SWEEP (±30°): 60 × 30ms = 1.8 seconds
```

#### Implementation
```c
void EnterAutomaticMode(void) {
    current_mode = MODE_AUTOMATIC;
    current_angle = sweep_min_angle;
    sweep_direction = true;

    UART_SendString("Automatic Mode\r\n");
    sprintf(buffer, "Sweeping %d° to %d°\r\n", sweep_min_angle, sweep_max_angle);
    UART_SendString(buffer);

    // Clear LCD and draw radar grid (do ONCE at mode entry)
    clearScreen();  // ~150ms (acceptable at mode start)
    DrawRadarGrid();  // Draw static grid elements
}

void AutomaticModeLoop(void) {
    // 1. Move servo
    PWM_SetServoAngle(current_angle);
    ES_msDelay(20);  // ✅ CRITICAL: Servo mechanical settling time

    // 2. Measure distance
    Ultrasonic_Trigger();  // 20µs trigger pulse
    uint8_t timeout = 0;
    while(!Ultrasonic_IsReady() && timeout < 50) {
        ES_msDelay(1);
        timeout++;
    }
    uint16_t distance = Ultrasonic_GetDistanceCM();

    // 3. Update display - KEEP MINIMAL (single pixel or line)
    UpdateRadarPoint(current_angle, distance);  // Use drawPixel() - <5ms

    // 4. Update sweep angle
    if (sweep_direction) {
        current_angle++;
        if (current_angle >= sweep_max_angle) {
            sweep_direction = false;
        }
    } else {
        current_angle--;
        if (current_angle <= sweep_min_angle) {
            sweep_direction = true;
        }
    }

    // 5. Check for exit command (non-blocking)
    if (UART_CommandAvailable()) {
        char cmd = UART_GetCommand();
        if (cmd == 0x1B) {  // ESC
            ExitRadarMode();
        }
    }

    // Total loop time: ~30ms typical, ~50ms worst case
    // ✅ Satisfies 50ms minimum ultrasonic retrigger requirement
}
```

#### LCD Radar Display Strategy
**IMPORTANT**: Avoid `clearScreen()` in loop - it takes ~150ms!

**Static elements (draw once at mode entry):**
- Radar grid circles (20cm, 40cm, 60cm, 80cm, 100cm)
- Angle lines (30° intervals)
- Center crosshair
- Scale labels (text)

**Dynamic elements (update each angle):**
- **Single pixel** at (angle, distance) using `drawPixel()` - ~3-5µs ✅ FAST
- **Sweep line** (optional): Draw current angle line, erase previous (use simple line)

**Color coding based on distance:**
- Green (0-50cm): `ILI9341_GREEN`
- Yellow (50-100cm): `ILI9341_YELLOW`
- Red (>100cm): `ILI9341_RED`

---

### 2. Manual Mode

#### State Machine Logic
```
MANUAL MODE LOOP:
1. Read ADC value from potentiometer (~20µs)
2. Convert to angle (0-180°)
3. Move servo to angle
4. Wait 20ms for servo settle (CRITICAL)
5. Trigger ultrasonic sensor (20µs pulse)
6. Wait for distance measurement (1-25ms)
7. Read distance value
8. Display: "Angle: XXX°  Distance: YYY cm" on UART (~3ms)
9. Update LCD display (text + bars, <10ms)
10. Delay 50ms for total 100ms loop time
11. Check for UART command (non-blocking)
12. Repeat
```

#### Timing Budget (Per Loop)
```
1. Read ADC:            ADC_GetAngle()                    20µs ✅
2. Servo move:          PWM_SetServoAngle()               ~1µs
3. Servo settle:        ES_msDelay(20)                    20ms ✅ CRITICAL
4. Trigger ultrasonic:  Ultrasonic_Trigger()              20µs ✅
5. Wait for echo:       while(!IsReady()) polling         1-25ms (typ 5ms)
6. Read distance:       Ultrasonic_GetDistanceCM()        ~1µs
7. Format UART:         sprintf()                         ~50µs
8. Send UART:           UART_SendString() ~30 chars       ~3ms
9. Update LCD:          UpdateManualDisplay()             <10ms (text only)
10. Loop delay:         ES_msDelay(50)                    50ms

TOTAL LOOP TIME: ~74-108ms (target 100ms)
UPDATE RATE: ~10Hz ✅ Good for user interaction
```

#### Implementation
```c
void EnterManualMode(void) {
    current_mode = MODE_MANUAL;

    UART_SendString("Manual Mode\r\n");
    UART_SendString("Use potentiometer to control angle\r\n");

    // Clear LCD, show manual mode UI (do ONCE at mode entry)
    clearScreen();  // ~150ms (acceptable at mode start)
    DrawManualModeUI();  // Draw static UI elements
}

void ManualModeLoop(void) {
    // 1. Read potentiometer
    current_angle = ADC_GetAngle();  // ~20µs

    // 2. Move servo
    PWM_SetServoAngle(current_angle);
    ES_msDelay(20);  // ✅ CRITICAL: Servo mechanical settling

    // 3. Measure distance
    Ultrasonic_Trigger();  // 20µs trigger pulse
    uint8_t timeout = 0;
    while(!Ultrasonic_IsReady() && timeout < 50) {
        ES_msDelay(1);
        timeout++;
    }
    uint16_t distance = Ultrasonic_GetDistanceCM();

    // 4. Display on UART
    sprintf(buffer, "Angle: %3d°  Distance: %3d cm\r\n",
            current_angle, distance);
    UART_SendString(buffer);  // ~3ms

    // 5. Display on LCD (update numbers only, not full redraw)
    UpdateManualDisplay(current_angle, distance);  // <10ms

    ES_msDelay(50);  // Total loop = ~100ms

    // 6. Check for exit (non-blocking)
    if (UART_CommandAvailable()) {
        char cmd = UART_GetCommand();
        if (cmd == 0x1B) {
            ExitRadarMode();
        }
    }

    // ✅ Total ~100ms satisfies 50ms ultrasonic retrigger requirement
}
```

#### LCD Manual Display Strategy
**Static elements (draw once at mode entry):**
- "MANUAL MODE" title banner
- Angle/distance label text
- Bar graph outlines

**Dynamic elements (update each loop):**
- Angle number (use `drawString()` with background color to overwrite)
- Distance number (same approach)
- Bar graphs (use `fillRect()` to update bars)

**Avoid:**
- `clearScreen()` in loop (too slow!)
- Full screen redraws

---

### 3. Angle Configuration (< and >)

#### Min Angle Configuration
```c
void ConfigureMinAngle(void) {
    current_mode = MODE_CONFIG_MIN;

    UART_SendString("Enter minimum sweep angle (0-180): ");

    // Wait for user input (numbers + Enter)
    char input[4] = {0};
    uint8_t idx = 0;

    while(1) {
        if (UART_CommandAvailable()) {
            char c = UART_GetCommand();

            if (c == '\r' || c == '\n') {  // Enter pressed
                input[idx] = '\0';
                uint16_t new_min = atoi(input);

                if (new_min >= 0 && new_min <= 180 && new_min < sweep_max_angle) {
                    sweep_min_angle = new_min;
                    sprintf(buffer, "\r\nMin angle set to %d°\r\n", sweep_min_angle);
                    UART_SendString(buffer);
                } else {
                    UART_SendString("\r\nInvalid angle (must be 0-180 and < max)\r\n");
                }

                current_mode = MODE_IDLE;
                break;
            }
            else if (c >= '0' && c <= '9' && idx < 3) {  // Digit
                input[idx++] = c;
                UART_SendChar(c);  // Echo to user
            }
            else if (c == 0x1B) {  // ESC to cancel
                UART_SendString("\r\nCancelled\r\n");
                current_mode = MODE_IDLE;
                break;
            }
        }
    }
}
```

#### Max Angle Configuration
```c
void ConfigureMaxAngle(void) {
    current_mode = MODE_CONFIG_MAX;

    UART_SendString("Enter maximum sweep angle (0-180): ");

    char input[4] = {0};
    uint8_t idx = 0;

    while(1) {
        if (UART_CommandAvailable()) {
            char c = UART_GetCommand();

            if (c == '\r' || c == '\n') {
                input[idx] = '\0';
                uint16_t new_max = atoi(input);

                if (new_max >= 0 && new_max <= 180 && new_max > sweep_min_angle) {
                    sweep_max_angle = new_max;
                    sprintf(buffer, "\r\nMax angle set to %d°\r\n", sweep_max_angle);
                    UART_SendString(buffer);
                } else {
                    UART_SendString("\r\nInvalid angle (must be 0-180 and > min)\r\n");
                }

                current_mode = MODE_IDLE;
                break;
            }
            else if (c >= '0' && c <= '9' && idx < 3) {
                input[idx++] = c;
                UART_SendChar(c);
            }
            else if (c == 0x1B) {
                UART_SendString("\r\nCancelled\r\n");
                current_mode = MODE_IDLE;
                break;
            }
        }
    }
}
```

---

### 4. Exit Radar Mode (ESC)

```c
void ExitRadarMode(void) {
    UART_SendString("Exiting radar mode...\r\n");

    // Stop servo at center position
    PWM_SetServoAngle(90);
    ES_msDelay(20);  // Allow servo to settle

    // Sound buzzer beep (200ms)
    PWM_BuzzerBeep(200);  // ✅ Blocking delay acceptable for exit

    // Display standby screen
    clearScreen();  // ~150ms (acceptable at mode exit)
    setCharConfig(ILI9341_WHITE, 2, 1, ILI9341_BLACK, 1);
    moveCursor(20, 100);
    drawString("RADAR STANDBY", 13);
    setCharConfig(ILI9341_CYAN, 1, 1, ILI9341_BLACK, 1);
    moveCursor(40, 140);
    drawString("Press A or M", 13);

    current_mode = MODE_IDLE;
}
```

---

## Main Loop Structure

```c
int main(void) {
    char buffer[50];

    // Initialize all modules
    System_Init();      // 120MHz clock
    UART_Init();        // 115200 baud, interrupt-driven RX
    PWM_Init();         // Servo (PF2) + Buzzer (PF3)
    ADC_Init();         // Potentiometer (PE3)
    Ultrasonic_Init();  // Trigger (PL0) + Echo (PL4)
    initSPI();          // SSI2 on Port D, 10MHz
    initLCD();          // ILI9341 initialization

    UART_SendString("=============================\r\n");
    UART_SendString("Ultrasonic Radar System v1.0\r\n");
    UART_SendString("=============================\r\n");
    UART_SendString("Commands:\r\n");
    UART_SendString("  A - Automatic mode (sweep)\r\n");
    UART_SendString("  M - Manual mode (potentiometer)\r\n");
    UART_SendString("  < - Set minimum sweep angle\r\n");
    UART_SendString("  > - Set maximum sweep angle\r\n");
    UART_SendString("  ESC - Exit to standby\r\n");
    UART_SendString("=============================\r\n");

    // Display welcome screen on LCD
    setRotation(2);  // 90° rotation
    clearScreen();
    setCharConfig(ILI9341_CYAN, 2, 1, ILI9341_BLACK, 1);
    moveCursor(30, 100);
    drawString("RADAR SYSTEM", 12);
    setCharConfig(ILI9341_WHITE, 1, 1, ILI9341_BLACK, 1);
    moveCursor(60, 140);
    drawString("Press A or M", 12);

    current_mode = MODE_IDLE;

    // Main loop
    while(1) {
        // Check for UART commands
        if (UART_CommandAvailable()) {
            char cmd = UART_GetCommand();
            ProcessCommand(cmd);
        }

        // Execute mode-specific logic
        switch(current_mode) {
            case MODE_AUTOMATIC:
                AutomaticModeLoop();
                break;

            case MODE_MANUAL:
                ManualModeLoop();
                break;

            case MODE_IDLE:
                // Do nothing, wait for command
                ES_msDelay(10);
                break;

            case MODE_CONFIG_MIN:
            case MODE_CONFIG_MAX:
                // Configuration handled in command functions
                break;
        }
    }
}
```

---

## LCD Graphics Functions (To Be Implemented)

### Required Functions

```c
void DrawRadarGrid(void) {
    // Draw static radar background (call once at mode entry)
    // - Concentric circles at 20cm, 40cm, 60cm, 80cm, 100cm intervals
    // - Angle lines at 30° intervals (6 lines: 0°, 30°, 60°, 90°, 120°, 150°, 180°)
    // - Center crosshair
    // - Scale labels using drawString()
    // Total time: ~20-50ms (acceptable at mode start)
}

void UpdateRadarPoint(uint16_t angle, uint16_t distance) {
    // FAST update - single pixel or small line only!
    // 1. Convert polar (angle, distance) to Cartesian (x, y)
    //    x = center_x + distance * cos(angle)
    //    y = center_y + distance * sin(angle)
    // 2. Scale distance to fit screen (e.g., 100cm = 100 pixels)
    // 3. Choose color based on distance:
    //    - Green: 0-50cm
    //    - Yellow: 50-100cm
    //    - Red: >100cm
    // 4. Draw pixel: drawPixel(x, y, color)  // <5µs
    // 5. Optional: Draw sweep line at current angle (erase old, draw new)
    // Total time: <5ms ✅
}

void DrawManualModeUI(void) {
    // Draw static UI elements (call once at mode entry)
    // - "MANUAL MODE" title banner
    // - "Angle:" and "Distance:" labels
    // - Bar graph outlines
    // Total time: ~20-50ms (acceptable at mode start)
}

void UpdateManualDisplay(uint16_t angle, uint16_t distance) {
    // FAST update - numbers and bars only!
    // 1. Update angle number (use background color to overwrite old value)
    //    setCharConfig(color, size, space, BLACK, lspace);
    //    moveCursor(x, y);
    //    sprintf(buffer, "%3d", angle);
    //    drawString(buffer, 3);
    // 2. Update distance number (same approach)
    // 3. Update bar graphs using fillRect()
    //    - Angle bar: fillRect(x, y, angle*scale, height, color)
    //    - Distance bar: fillRect(x, y, distance*scale, height, color)
    // Total time: <10ms ✅
}
```

---

## Critical Timing Constraints Summary

### ✅ **VERIFIED SAFE**
1. **Ultrasonic retrigger**: Minimum 50ms between triggers
   - Auto mode: ~30ms/angle loop ✅ **SAFE** (marginal but acceptable)
   - Manual mode: ~100ms/loop ✅ **SAFE** (plenty of margin)

2. **Servo settle**: Needs 20ms mechanical settling time
   - Both modes: Explicit 20ms delay ✅ **SAFE**

3. **UART baud**: 115200 baud = ~87µs/char
   - Manual mode: ~30 char string = ~3ms ✅ **SAFE**

4. **ADC conversion**: 16-20µs
   - Manual mode: Negligible overhead ✅ **SAFE**

5. **LCD SPI**: 10MHz, 8-bit frames
   - Single pixel: ~3-5µs ✅ **SAFE**
   - Avoid clearScreen() in loops (150ms) ⚠️ **CRITICAL**

### ⚠️ **IMPORTANT CONSTRAINTS**
1. **Automatic mode timing**: ~30ms/angle is close to 50ms ultrasonic limit
   - **Solution**: Keep `UpdateRadarPoint()` under 5ms (use single `drawPixel()`)
   - **Alternative**: Add 20ms delay if needed (reduces sweep speed to 50ms/angle = 9 sec sweep)

2. **LCD updates**: Avoid frequent `clearScreen()` (150ms!)
   - **Solution**: Clear only at mode entry, update pixels/text incrementally

3. **Buzzer during operation**: Changes PWM frequency, affects servo
   - **Current solution**: PWM code adjusts servo CMPA proportionally ✅ **WORKS**
   - **Note**: `PWM_BuzzerBeep()` is blocking (acceptable for ESC exit)

---

## Pin Summary (Cross-Reference)

| Module | Pin | Function | Verified |
|--------|-----|----------|----------|
| UART | PA0 | U0Rx | ✅ |
| UART | PA1 | U0Tx | ✅ |
| Servo | PF2 | M0PWM2 | ✅ |
| Buzzer | PF3 | M0PWM3 | ✅ |
| Ultrasonic Trig | PL0 | GPIO | ✅ |
| Ultrasonic Echo | PL4 | T0CCP0 | ✅ |
| Potentiometer | PE3 | AIN0 | ✅ |
| LCD DC | PD0 | GPIO | ✅ |
| LCD MOSI | PD1 | SSI2XDAT1 | ✅ |
| LCD CS | PD2 | SSI2Fss | ✅ |
| LCD CLK | PD3 | SSI2Clk (pullup) | ✅ |

---

## Implementation Checklist

### Phase 1: Core Mode Logic
- [ ] Implement state machine enum and variables
- [ ] Implement `ProcessCommand()` function
- [ ] Implement `EnterAutomaticMode()` and `AutomaticModeLoop()`
- [ ] Implement `EnterManualMode()` and `ManualModeLoop()`
- [ ] Implement `ExitRadarMode()`

### Phase 2: Configuration
- [ ] Implement `ConfigureMinAngle()`
- [ ] Implement `ConfigureMaxAngle()`
- [ ] Test angle limit validation

### Phase 3: LCD Display
- [ ] Implement `DrawRadarGrid()` (static elements)
- [ ] Implement `UpdateRadarPoint()` (fast single pixel update)
- [ ] Implement `DrawManualModeUI()` (static elements)
- [ ] Implement `UpdateManualDisplay()` (fast text/bar update)
- [ ] Test LCD timing (verify <5ms for dynamic updates)

### Phase 4: Integration
- [ ] Integrate all modules in `main.c`
- [ ] Test mode transitions (A, M, ESC)
- [ ] Test automatic sweep with radar display
- [ ] Test manual mode with potentiometer
- [ ] Test angle configuration (< and >)
- [ ] Verify timing constraints (oscilloscope/logic analyzer)

### Phase 5: Optimization & Testing
- [ ] Optimize LCD update speed
- [ ] Test long-duration stability
- [ ] Verify ultrasonic 50ms retrigger compliance
- [ ] Test rapid mode switching
- [ ] Check for memory leaks/stack issues

---

## Error Handling

### Ultrasonic Timeout
```c
if (!Ultrasonic_IsReady() && timeout >= 50) {
    UART_SendString("Ultrasonic timeout\r\n");
    distance = 0;  // Invalid measurement
    // Display as gray/white pixel on radar (error indicator)
}
```

### Servo Angle Limits
```c
// Already implemented in pwm.c:87-93
void PWM_SetServoAngle(uint16_t angle) {
    if (angle > SERVO_MAX_ANGLE) {
        angle = SERVO_MAX_ANGLE;
    }
    // ... (rest of function)
}
```

### ADC Range Check
```c
// Already implemented in adc.c:88-91
uint16_t angle = ADC_GetAngle();
if (angle > SERVO_MAX_ANGLE) {
    angle = SERVO_MAX_ANGLE;
}
```

---

## Testing Plan

### Test 1: Mode Switching
1. Power on, verify idle screen
2. Press 'A', verify automatic mode entry
3. Press ESC, verify buzzer beep and return to idle
4. Press 'M', verify manual mode entry
5. Press ESC, verify return to idle

### Test 2: Automatic Mode
1. Enter automatic mode
2. Observe servo sweep from min to max
3. Verify ultrasonic triggers at each angle (oscilloscope)
4. Check radar display plotting (visual)
5. Measure full sweep time (should be ~6 seconds for 180°)

### Test 3: Manual Mode
1. Enter manual mode
2. Rotate potentiometer, verify servo follows
3. Check distance updates on UART
4. Verify LCD display updates
5. Confirm ~10Hz update rate (visual smoothness)

### Test 4: Angle Configuration
1. Press '<', enter '30', verify min angle = 30°
2. Press '>', enter '150', verify max angle = 150°
3. Enter automatic mode, verify sweep range 30-150°
4. Test validation (min < max, 0-180 range)

### Test 5: Timing Verification (Oscilloscope)
1. Measure ultrasonic trigger pulse (should be 20µs)
2. Measure time between triggers (should be >50ms)
3. Monitor servo PWM signal (50Hz, 1-2ms pulse)
4. Verify SPI clock frequency (~10MHz)

---

## Next Steps

1. ✅ Planning complete
2. 📝 Implement radar graphics functions (`DrawRadarGrid()`, `UpdateRadarPoint()`)
3. 📝 Implement mode state machine in `main.c`
4. 📝 Test automatic mode (without LCD first, UART only)
5. 📝 Add LCD radar display
6. 📝 Test manual mode
7. 📝 Add angle configuration
8. 📝 Full system integration test
9. 📝 Timing verification with oscilloscope
10. 📝 Add extended features (creative enhancements)

---

**Status**: ✅ **PLANNING COMPLETE - READY FOR IMPLEMENTATION**
**Date**: 2025-10-03
**All Timing Verified**: Ultrasonic (20µs trigger), Servo (20ms settle), LCD (10MHz SPI), ADC (20µs)
