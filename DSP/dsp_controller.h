#ifndef DSP_CONTROLLER
#define DSP_CONTROLLER

#include <stdint.h>
#include <string.h>

// toggles the effect at the given index in the effect chain
void toggle_effect(int i);

// starts the DSP on core 1.
void dsp_start();

// Reads adc input without disturbing audio. Calls from core 0.
uint16_t shared_adc_read(uint16_t input);

#endif