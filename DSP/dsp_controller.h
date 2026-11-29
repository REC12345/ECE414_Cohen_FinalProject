#ifndef DSP_CONTROLLER
#define DSP_CONTROLLER

#include <stdint.h>
#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "hardware/adc.h"

// toggles the effect at the given index in the effect chain
void toggle_effect(uint8_t i);

// starts the DSP on core 1.
void dsp_start();

// Reads a given adc input without disturbing audio.
uint16_t shared_adc_read(uint8_t input);

#endif