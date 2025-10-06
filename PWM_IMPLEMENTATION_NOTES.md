# PWM Implementation Notes

## Hardware Configuration

### PWM Module 0, Generator 1
- **M0PWM2 (PF2, Pin 44)**: Servo motor control
- **M0PWM3 (PF3, Pin 45)**: Piezo buzzer control

### Clock Configuration
- **System Clock**: 120 MHz
- **PWM Clock Divider**: /64
- **PWM Clock**: 120 MHz / 64 = 1.875 MHz
- **Register**: `PWM0->CC = 0x00000105` (USEPWMDIV | PWMDIV=5)

## Critical Configuration Details

### GPIO Setup (Port F)
- **PCTL Value**: `0x6` for PWM function (NOT 0x5!)
  - Reference: Pin Assignments PDF shows M0PWM2/M0PWM3 in column 6
- **Complete Setup**:
  ```c
  GPIOF_AHB->DIR |= (1 << 2) | (1 << 3);      // Set as output
  GPIOF_AHB->AFSEL |= (1 << 2) | (1 << 3);    // Enable alternate function
  GPIOF_AHB->PCTL &= ~0x0000FF00;             // Clear PMC2 and PMC3
  GPIOF_AHB->PCTL |= 0x00006600;              // PMC2=6, PMC3=6
  GPIOF_AHB->DEN |= (1 << 2) | (1 << 3);      // Digital enable
  ```

### PWM Generator Actions (Down-Count Mode)
For proper PWM operation with HIGH on reload, LOW on compare match:

**GENA (for M0PWM2/Servo on PF2)**:
```c
PWM0->_1_GENA = (0x3 << 2) | (0x2 << 6);
// Bits 3:2 (ACTLOAD) = 3 (Drive High)
// Bits 7:6 (ACTCMPAD) = 2 (Drive Low)
```

**GENB (for M0PWM3/Buzzer on PF3)**:
```c
PWM0->_1_GENB = (0x3 << 2) | (0x2 << 10);
// Bits 3:2 (ACTLOAD) = 3 (Drive High)
// Bits 11:10 (ACTCMPBD) = 2 (Drive Low)
```

**CRITICAL**: ACTCMPBD is bits 11:10, NOT 9:8!

## Duty Cycle Formula (KEY DISCOVERY)

### The Pattern
After extensive testing, discovered:
- **Smaller CMPB value = BRIGHTER/Higher duty cycle**
- **Larger CMPB value = DIMMER/Lower duty cycle**

### Test Results (LOAD = 37499)
| CMPB Value | LED Brightness | Duty Cycle |
|------------|---------------|------------|
| 100        | BRIGHTEST     | ~100%      |
| 9,000      | Bright        | ~75%       |
| 18,750     | Medium        | ~50%       |
| 28,000     | Dim           | ~25%       |
| 37,498     | OFF           | ~0%        |

### Correct Formula
```c
// For down-count mode with high-on-reload, low-on-match:
CMPB = LOAD * (1 - duty_percentage/100)

// Examples:
// 100% duty: CMPB = 0
// 75% duty:  CMPB = (LOAD-1) / 4
// 50% duty:  CMPB = (LOAD-1) / 2
// 0% duty:   CMPB = LOAD - 2  (NOT LOAD-1!)
```

**Important**: For true 0% (OFF), use `CMPB = LOAD - 2 = 37498`, NOT `LOAD - 1 = 37499`

## Servo Configuration (50Hz)

### Timing
- **Frequency**: 50 Hz (20ms period)
- **LOAD Value**: 1,875,000 / 50 = 37,500
- **LOAD Register**: `PWM0->_1_LOAD = 37499` (LOAD - 1)

### Pulse Width Calculations
- **PWM Clock Cycle**: 1 / 1.875 MHz = 0.533 µs
- **1ms pulse** = 1875 cycles (0°)
- **1.5ms pulse** = 2812 cycles (90°)
- **2ms pulse** = 3750 cycles (180°)

### Servo Angle Control
```c
// Linear interpolation for angle
pulse_width = 1875 + (angle * (3750 - 1875) / 180);

// Compare value (inverted from pulse width)
PWM0->_1_CMPA = SERVO_LOAD - pulse_width;
```

## Buzzer Configuration (3kHz Tone)

### Timing
- **Frequency**: 3000 Hz
- **LOAD Value**: 1,875,000 / 3000 = 625
- **LOAD Register**: `PWM0->_1_LOAD = 624` (LOAD - 1)

### Duty Cycle for Tone
- **50% duty** (moderate volume): `CMPB = (LOAD-1) / 2 = 312`
- **75% duty** (louder): `CMPB = (LOAD-1) / 4 = 156`

### Buzzer Control Functions
```c
void PWM_BuzzerOn(void) {
    PWM0->_1_CTL = 0;                      // Disable generator
    PWM0->_1_LOAD = 624;                   // 3kHz frequency
    PWM0->_1_CMPB = 312;                   // 50% duty cycle
    PWM0->_1_CTL = (1 << 0);               // Re-enable generator
}

void PWM_BuzzerOff(void) {
    PWM0->_1_CTL = 0;                      // Disable generator
    PWM0->_1_LOAD = 37499;                 // Back to 50Hz
    PWM0->_1_CMPB = 37498;                 // 0% duty (OFF)
    PWM0->_1_CTL = (1 << 0);               // Re-enable generator
}
```

## Common Pitfalls & Lessons Learned

1. **Wrong PCTL Value**: Initially used 0x5, but PWM requires 0x6 (column 6 in datasheet)

2. **Wrong GENB Bit Positions**:
   - ❌ ACTCMPBD at bits 9:8 → PWM doesn't work
   - ✓ ACTCMPBD at bits 11:10 → PWM works correctly

3. **Duty Cycle Confusion**:
   - Initially thought larger CMPB = higher duty (WRONG)
   - Actually: smaller CMPB = higher duty (CORRECT)

4. **Off State Issue**:
   - `CMPB = LOAD-1` doesn't give true OFF
   - Must use `CMPB = LOAD-2` for 0% duty cycle

5. **LED Testing at 3kHz**:
   - LED appears constantly ON (can't blink at 3kHz)
   - Brightness indicates duty cycle (dim = 50%, bright = 100%)

## Hardware Connections

### Buzzer
- **Positive (+)**: PF3 (Pin 45)
- **Negative (-)**: GND
- **Type**: Passive piezo buzzer (requires PWM signal)

### LED Test Circuit (for verification)
- **Anode**: PF3 (Pin 45)
- **220Ω Resistor**: Between PF3 and LED
- **Cathode**: GND

## Verification Steps

1. **GPIO Configuration Test**: Set PF3 as regular GPIO output, verify LED blinks
2. **PWM Enable/Disable Test**: Toggle `PWM0->ENABLE` bit, verify LED turns on/off
3. **Duty Cycle Test**: Vary CMPB values, observe LED brightness changes
4. **Buzzer Test**: Connect piezo buzzer, verify audible tone at configured frequency

## Register Summary

| Register | Value | Purpose |
|----------|-------|---------|
| `SYSCTL->RCGCPWM` | `0x01` | Enable PWM0 clock |
| `SYSCTL->RCGCGPIO` | `0x20` | Enable GPIOF clock |
| `PWM0->CC` | `0x105` | PWM clock /64 divider |
| `PWM0->_1_CTL` | `0x01` | Enable generator, down-count mode |
| `PWM0->_1_GENA` | `0x8C` | Servo: high on reload, low on CMPA |
| `PWM0->_1_GENB` | `0x80C` | Buzzer: high on reload, low on CMPB |
| `PWM0->_1_LOAD` | `37499` | 50Hz servo period (or 624 for 3kHz buzzer) |
| `PWM0->ENABLE` | `0x0C` | Enable PWM2 and PWM3 outputs |
| `GPIOF_AHB->PCTL` | `0x6600` | PWM function on PF2/PF3 |

---

**Date**: 2025-10-01
**Status**: ✅ PWM Working, Buzzer Functional
