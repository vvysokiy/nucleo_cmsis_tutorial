#ifndef APP_FREQMETER_H
#define APP_FREQMETER_H

#include <stdint.h>
#include <stdbool.h>

void freqmeterInit(void);
bool freqmeterRead(uint32_t *freqHz, uint32_t *dutyPct);

extern volatile uint32_t g_cap_period;
extern volatile uint32_t g_cap_high;
extern volatile uint8_t  g_cap_ready;

#endif /* APP_FREQMETER_H */