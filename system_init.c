#include "ES.h"
#include <stdint.h>

static uint32_t system_frequency;

void System_Init(void) {
    // Set system clock to 120MHz using ES library
    system_frequency = ES_setSystemClk(120);
}

uint32_t System_GetClock(void) {
    return system_frequency;
}