#include "mode_control.h"
#include "uart.h"
#include "pwm.h"
#include "adc.h"
#include "ultrasonic.h"
#include "lcd.h"
#include "LCD_Display.h"
#include "ES.h"
#include <stdio.h>
#include <math.h>
#include <stdlib.h>

/******************************************************************************
 * Private Constants
 *****************************************************************************/
#define PI 3.14159265
#define ESC_KEY 0x1B

/******************************************************************************
 * Private Variables
 *****************************************************************************/
static SystemMode current_mode = MODE_IDLE;
static uint16_t min_angle = 0;
static uint16_t max_angle = 180;
static uint16_t current_angle = 0;  // For AUTO mode sweep

/******************************************************************************
 * Private Function Prototypes
 *****************************************************************************/
static void DisplayStartupScreen(void);
static void DisplayModeStatus(SystemMode mode);
static void PrepareAutoModeScreen(void);
static void PrepareManualModeScreen(void);
static void ExecuteAutoMode(void);
static void ExecuteManualMode(void);
static uint16_t getDistanceColor(uint16_t distance);
static void drawRadarLine(uint16_t angle, uint16_t distance);
static void drawSimpleLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
static void clearRadarArea(void);
static uint16_t ReadAngleFromUART(void);

/******************************************************************************
 * ModeControl_Init
 * Initialize mode control system and display welcome screen
 *****************************************************************************/
void ModeControl_Init(void) {
    current_mode = MODE_IDLE;
    DisplayStartupScreen();
    UART_SendString("System Ready. Commands: A=Auto, M=Manual, <=Min, >=Max, ESC=Exit\r\n");
}

/******************************************************************************
 * ModeControl_ProcessCommand
 * Process UART command and handle mode transitions
 *****************************************************************************/
void ModeControl_ProcessCommand(char cmd) {
    char buffer[100];

    switch(cmd) {
        case 'A':
        case 'a':
            current_mode = MODE_AUTO;
            current_angle = min_angle;  // Start at min angle
            PrepareAutoModeScreen();
            UART_SendString("Entering AUTO mode\r\n");
            break;

        case 'M':
        case 'm':
            current_mode = MODE_MANUAL;
            PrepareManualModeScreen();
            UART_SendString("Entering MANUAL mode\r\n");
            break;

        case '<':
            current_mode = MODE_CONFIG_MIN;
            UART_SendString("\r\n=== Configure Minimum Angle ===\r\n");
            min_angle = ReadAngleFromUART();

            // Validate: min must be < max
            if (min_angle >= max_angle) {
                min_angle = (max_angle > 10) ? (max_angle - 10) : 0;
                sprintf(buffer, "Adjusted to %d deg (must be < max %d deg)\r\n", min_angle, max_angle);
                UART_SendString(buffer);
            } else {
                sprintf(buffer, "Min angle set to %d deg\r\n", min_angle);
                UART_SendString(buffer);
            }

            current_mode = MODE_IDLE;
            DisplayStartupScreen();
            break;

        case '>':
            current_mode = MODE_CONFIG_MAX;
            UART_SendString("\r\n=== Configure Maximum Angle ===\r\n");
            max_angle = ReadAngleFromUART();

            // Validate: max must be > min
            if (max_angle <= min_angle) {
                max_angle = (min_angle < 170) ? (min_angle + 10) : 180;
                sprintf(buffer, "Adjusted to %d deg (must be > min %d deg)\r\n", max_angle, min_angle);
                UART_SendString(buffer);
            } else {
                sprintf(buffer, "Max angle set to %d deg\r\n", max_angle);
                UART_SendString(buffer);
            }

            current_mode = MODE_IDLE;
            DisplayStartupScreen();
            break;

        case ESC_KEY:
            PWM_BuzzerBeep(200);  // 200ms beep
            current_mode = MODE_IDLE;
            DisplayStartupScreen();
            UART_SendString("Exiting to IDLE mode\r\n");
            break;

        default:
            // Ignore invalid commands silently
            break;
    }
}

/******************************************************************************
 * ModeControl_Execute
 * Execute current mode logic (called from main loop)
 *****************************************************************************/
void ModeControl_Execute(void) {
    switch(current_mode) {
        case MODE_IDLE:
            // Do nothing, just wait for command
            break;

        case MODE_AUTO:
            ExecuteAutoMode();
            break;

        case MODE_MANUAL:
            ExecuteManualMode();
            break;

        case MODE_CONFIG_MIN:
        case MODE_CONFIG_MAX:
            // Config modes handled in ProcessCommand for now
            break;
    }
}

/******************************************************************************
 * ModeControl_GetMode
 * Get current system mode
 *****************************************************************************/
SystemMode ModeControl_GetMode(void) {
    return current_mode;
}

/******************************************************************************
 * ModeControl_GetMinAngle
 * Get configured minimum sweep angle
 *****************************************************************************/
uint16_t ModeControl_GetMinAngle(void) {
    return min_angle;
}

/******************************************************************************
 * ModeControl_GetMaxAngle
 * Get configured maximum sweep angle
 *****************************************************************************/
uint16_t ModeControl_GetMaxAngle(void) {
    return max_angle;
}

/******************************************************************************
 * DisplayStartupScreen (Private)
 * Display welcome screen on LCD
 *****************************************************************************/
static void DisplayStartupScreen(void) {
    clearScreen();

    // Title - split into two lines for cool effect
    // Y coordinates inverted: use high values for top of screen
    setCharConfig(ILI9341_CYAN, 2, 1, ILI9341_BLACK, 1);
    moveCursor(75, 225);  // x=80-5=75, y=230-5=225 (inverted: -5 moves down)
    drawString("ULTRASONIC", 10);
    moveCursor(105, 200);  // x=110-5=105, y=205-5=200
    drawString("RADAR", 5);

    // Instructions header
    setCharConfig(ILI9341_WHITE, 1, 1, ILI9341_BLACK, 1);
    moveCursor(110, 165);  // y=175-10=165 (inverted: -10 moves down)
    drawString("Commands:", 9);

    // Commands list
    moveCursor(110, 148);  // y=158-10=148
    drawString("A = Auto", 8);

    moveCursor(110, 133);  // y=143-10=133
    drawString("M = Manual", 10);

    moveCursor(110, 118);  // y=128-10=118
    drawString("< = Min Angle", 13);

    moveCursor(110, 103);  // y=113-10=103
    drawString("> = Max Angle", 13);

    moveCursor(110, 88);  // y=98-10=88
    drawString("ESC = Exit", 10);

    // Display current angle range
    char range_buffer[30];
    setCharConfig(ILI9341_YELLOW, 1, 1, ILI9341_BLACK, 1);
    moveCursor(110, 63);  // y=73-10=63
    sprintf(range_buffer, "Range: %3d-%3d", min_angle, max_angle);
    drawString(range_buffer, 14);

    // Status at bottom
    setCharConfig(ILI9341_GREEN, 1, 1, ILI9341_BLACK, 1);
    moveCursor(130, 35);  // y=45-10=35
    drawString("Ready", 5);
}

/******************************************************************************
 * DisplayModeStatus (Private)
 * Display current mode on LCD status line
 *****************************************************************************/
static void DisplayModeStatus(SystemMode mode) {
    setCharConfig(ILI9341_YELLOW, 1, 1, ILI9341_BLACK, 1);

    // Use same centered position as startup title, +15 to the right
    switch(mode) {
        case MODE_IDLE:
            moveCursor(125, 225);  // x=110+15=125
            drawString("IDLE", 4);
            break;
        case MODE_AUTO:
            moveCursor(135, 225);  // x=110+15=125
            drawString("AUTO", 4);
            break;
        case MODE_MANUAL:
            moveCursor(125, 225);  // x=100+15=115
            drawString("MANUAL", 6);
            break;
        case MODE_CONFIG_MIN:
            moveCursor(125, 225);  // x=100+15=115
            drawString("CONFIG", 6);
            break;
        case MODE_CONFIG_MAX:
            moveCursor(125, 225);  // x=100+15=115
            drawString("CONFIG", 6);
            break;
    }
}

/******************************************************************************
 * PrepareAutoModeScreen (Private)
 * Prepare LCD for AUTO mode display
 *****************************************************************************/
static void PrepareAutoModeScreen(void) {
    clearScreen();
    DisplayModeStatus(MODE_AUTO);  // Draw AUTO text initially
}

/******************************************************************************
 * PrepareManualModeScreen (Private)
 * Prepare LCD for MANUAL mode display
 *****************************************************************************/
static void PrepareManualModeScreen(void) {
    clearScreen();
    DisplayModeStatus(MODE_MANUAL);

    // Instructions - centered with inverted Y, moved down from title area
    setCharConfig(ILI9341_WHITE, 1, 1, ILI9341_BLACK, 1);
    moveCursor(110, 190);  // x=80+15=95, Below mode status
    drawString("Adjust pot to", 13);
    moveCursor(125, 175);  // x=90+15=105
    drawString("set angle", 9);
}

/******************************************************************************
 * ExecuteAutoMode (Private)
 * Execute automatic sweep mode logic
 *****************************************************************************/
static void ExecuteAutoMode(void) {
    char buffer[50];
    uint16_t distance;
    uint8_t timeout;

    // Display mode status on every frame to keep it visible
    DisplayModeStatus(MODE_AUTO);

    // Reset sweep when reaching max angle
    if (current_angle > max_angle) {
        current_angle = min_angle;
        clearRadarArea();
        UART_SendString("\r\n--- New Sweep ---\r\n");
    }

    // Set servo angle
    PWM_SetServoAngle(current_angle);
    ES_msDelay(20);  // Allow servo to settle

    // Trigger ultrasonic
    Ultrasonic_Trigger();
    timeout = 0;

    // Wait for measurement
    while(!Ultrasonic_IsReady() && timeout < 50) {
        ES_msDelay(1);
        timeout++;
    }

    // Get distance
    distance = Ultrasonic_GetDistanceCM();

    // Update angle text
    setCharConfig(ILI9341_WHITE, 1, 1, ILI9341_BLACK, 1);
    moveCursor(105, 60);  // x=90+15=105, Bottom area, inverted Y
    sprintf(buffer, "Angle: %3d deg", current_angle);
    drawString(buffer, 14);

    // Update distance text (color-coded) - at bottom
    uint16_t text_color = getDistanceColor(distance);
    setCharConfig(text_color, 1, 1, ILI9341_BLACK, 1);
    moveCursor(115, 35);  // x=90+15=105, Below angle text at bottom
    sprintf(buffer, "Dist:  %3d cm ", distance);
    drawString(buffer, 14);

    // Draw radar line
    drawRadarLine(current_angle, distance);

    // Display on UART
    sprintf(buffer, "Angle: %3d deg  Dist: %3d cm\r\n", current_angle, distance);
    UART_SendString(buffer);

    // Increment angle
    current_angle += 5;

    // Delay for timing
    ES_msDelay(120);
}

/******************************************************************************
 * ExecuteManualMode (Private)
 * Execute manual mode logic - potentiometer controls servo angle
 *****************************************************************************/
static void ExecuteManualMode(void) {
    char buffer[50];
    uint16_t angle;
    uint16_t distance;
    uint8_t timeout;
    static uint16_t uart_counter = 0;  // For UART output throttling

    // Read potentiometer angle (0-180°)
    angle = ADC_GetAngle();

    // Set servo to potentiometer angle
    PWM_SetServoAngle(angle);
    ES_msDelay(20);  // Allow servo to settle

    // Trigger ultrasonic measurement
    Ultrasonic_Trigger();
    timeout = 0;

    // Wait for measurement to complete
    while(!Ultrasonic_IsReady() && timeout < 50) {
        ES_msDelay(1);
        timeout++;
    }

    // Get distance measurement
    distance = Ultrasonic_GetDistanceCM();

    // Update LCD - Angle display - centered with inverted Y
    setCharConfig(ILI9341_WHITE, 1, 1, ILI9341_BLACK, 1);
    moveCursor(105, 110);  // x=90+15=105, Centered, below instructions
    sprintf(buffer, "Angle: %3d deg  ", angle);
    drawString(buffer, 16);

    // Update LCD - Distance display (color-coded) - centered with inverted Y
    uint16_t text_color = getDistanceColor(distance);
    setCharConfig(text_color, 1, 1, ILI9341_BLACK, 1);
    moveCursor(115, 85);  // x=90+15=105, Below angle
    sprintf(buffer, "Dist:  %3d cm   ", distance);
    drawString(buffer, 16);

    // UART output (throttled to every 5th reading = ~500ms)
    uart_counter++;
    if (uart_counter >= 5) {
        sprintf(buffer, "Manual: Angle=%3d deg, Dist=%3d cm\r\n", angle, distance);
        UART_SendString(buffer);
        uart_counter = 0;
    }

    // Update rate: 100ms per reading
    ES_msDelay(100);
}

/******************************************************************************
 * ReadAngleFromUART (Private)
 * Read numeric angle input from UART with validation and echo
 *****************************************************************************/
static uint16_t ReadAngleFromUART(void) {
    char input[4] = {0};  // Max 3 digits + null terminator
    uint8_t idx = 0;
    uint16_t angle;

    UART_SendString("Enter angle (0-180): ");

    while(1) {
        if (UART_CommandAvailable()) {
            char c = UART_GetCommand();

            // Enter key - finish input
            if (c == '\r' || c == '\n') {
                input[idx] = '\0';

                // Convert to integer
                angle = (uint16_t)atoi(input);

                // Validate and clamp to 0-180
                if (angle > 180) {
                    angle = 180;
                    UART_SendString("\r\nClamped to 180 deg\r\n");
                } else {
                    UART_SendString("\r\n");
                }

                return angle;
            }
            // Backspace handling
            else if (c == 0x08 || c == 0x7F) {
                if (idx > 0) {
                    idx--;
                    input[idx] = '\0';
                    UART_SendString("\b \b");  // Erase character on terminal
                }
            }
            // Valid digit
            else if (c >= '0' && c <= '9' && idx < 3) {
                input[idx++] = c;
                UART_SendChar(c);  // Echo character
            }
            // Invalid character - ignore silently
        }
    }
}

/******************************************************************************
 * Helper Functions
 *****************************************************************************/

static void drawSimpleLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color) {
    int16_t dx = abs(x1 - x0);
    int16_t dy = abs(y1 - y0);
    int16_t sx = (x0 < x1) ? 1 : -1;
    int16_t sy = (y0 < y1) ? 1 : -1;
    int16_t err = dx - dy;
    int16_t e2;

    while(1) {
        drawPixel(x0, y0, color);

        if (x0 == x1 && y0 == y1) break;

        e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }
}

static uint16_t getDistanceColor(uint16_t distance) {
    if (distance == 0 || distance > 30) {
        return ILI9341_DARKGREY;
    }
    if (distance <= 10) {
        return ILI9341_RED;
    }
    if (distance <= 20) {
        return ILI9341_YELLOW;
    }
    return ILI9341_GREEN;
}

static void drawRadarLine(uint16_t angle, uint16_t distance) {
    int16_t center_x = 160;
    int16_t center_y = 90;  // Higher Y = towards top with rotation(2)
    int16_t line_length;
    uint16_t line_color;

    // Calculate line length based on distance (0-30cm � 10-115 pixels)
    if (distance == 0 || distance > 30) {
        line_length = 10;
        line_color = ILI9341_DARKGREY;
    } else {
        line_length = 10 + (distance * 105 / 30);
        line_color = getDistanceColor(distance);
    }

    // Convert angle to radians
    float angle_rad = (float)angle * PI / 180.0;

    // Calculate endpoint
    int16_t end_x = center_x + (int16_t)(line_length * cos(angle_rad));
    int16_t end_y = center_y + (int16_t)(line_length * sin(angle_rad));

    // Draw line from center to endpoint
    drawSimpleLine(center_x, center_y, end_x, end_y, line_color);

    // Draw center point (white)
    drawPixel(center_x, center_y, ILI9341_WHITE);
    drawPixel(center_x+1, center_y, ILI9341_WHITE);
    drawPixel(center_x, center_y+1, ILI9341_WHITE);
    drawPixel(center_x+1, center_y+1, ILI9341_WHITE);
}

static void clearRadarArea(void) {
    // Clear entire screen except title area (y=225 and above)
    // Screen: 320x240, title at y=225, clear everything below
    fillRect(50, 70, 320, 210, ILI9341_BLACK);  // Full width (0-320), from y=0 to y=210
}
