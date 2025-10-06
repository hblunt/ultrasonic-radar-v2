#ifndef MODE_CONTROL_H
#define MODE_CONTROL_H

#include <stdint.h>
#include <stdbool.h>

/******************************************************************************
 * Mode Control Module
 *
 * Purpose: Manages system operating modes and state transitions for the
 *          Ultrasonic Radar system
 *
 * Modes:
 *   - IDLE: Waiting for user command (displays welcome screen)
 *   - AUTO: Automatic sweep mode (servo sweeps between min/max angles)
 *   - MANUAL: Manual mode (potentiometer controls servo angle)
 *   - CONFIG_MIN: Setting minimum sweep angle
 *   - CONFIG_MAX: Setting maximum sweep angle
 *
 * Commands:
 *   - 'A' or 'a': Enter automatic mode
 *   - 'M' or 'm': Enter manual mode
 *   - '<': Configure minimum sweep angle
 *   - '>': Configure maximum sweep angle
 *   - ESC (0x1B): Exit current mode, return to IDLE
 *****************************************************************************/

/******************************************************************************
 * System Mode Enumeration
 *****************************************************************************/
typedef enum {
    MODE_IDLE,          // Waiting for command
    MODE_AUTO,          // Automatic sweep mode
    MODE_MANUAL,        // Manual potentiometer control
    MODE_CONFIG_MIN,    // Configuring minimum angle
    MODE_CONFIG_MAX     // Configuring maximum angle
} SystemMode;

/******************************************************************************
 * Function: ModeControl_Init
 * Description: Initialize mode control system and display welcome screen
 * Parameters: None
 * Returns: None
 *****************************************************************************/
void ModeControl_Init(void);

/******************************************************************************
 * Function: ModeControl_ProcessCommand
 * Description: Process UART command and handle mode transitions
 * Parameters: cmd - Character command from UART
 * Returns: None
 *****************************************************************************/
void ModeControl_ProcessCommand(char cmd);

/******************************************************************************
 * Function: ModeControl_Execute
 * Description: Execute current mode logic (call from main loop)
 * Parameters: None
 * Returns: None
 *****************************************************************************/
void ModeControl_Execute(void);

/******************************************************************************
 * Function: ModeControl_GetMode
 * Description: Get current system mode
 * Parameters: None
 * Returns: Current SystemMode
 *****************************************************************************/
SystemMode ModeControl_GetMode(void);

/******************************************************************************
 * Function: ModeControl_GetMinAngle
 * Description: Get configured minimum sweep angle
 * Parameters: None
 * Returns: Minimum angle (0-180)
 *****************************************************************************/
uint16_t ModeControl_GetMinAngle(void);

/******************************************************************************
 * Function: ModeControl_GetMaxAngle
 * Description: Get configured maximum sweep angle
 * Parameters: None
 * Returns: Maximum angle (0-180)
 *****************************************************************************/
uint16_t ModeControl_GetMaxAngle(void);

#endif // MODE_CONTROL_H
