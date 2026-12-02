#include <string.h>

#include "../timer.h"
#include "dsp_controller.h"
#include "dac4822.h"
#include "dsp_effects.h"

#define AUDIO_GPIO 28 // GPIO28 = ADC input 2
#define AUDIO_INPUT 2
#define MIDSCALE 2048.0f

// variables directly effected by core 0 and core 1
static volatile bool aux_pending;
static volatile uint8_t aux_input;
static volatile uint16_t aux_result;

/* ---------------- Effect Settings ---------------- */
static distortion_t distortion = {
    .gain = 5.0f, 
    .level = 0.8f,
    .distortion_type = SOFT_CLIPPING
};
static tremolo_t tremolo = {
    .frequency = 5.0f, 
    .depth = 1.0f,
    .tremolo_waveform = TRIANGLE
};
static float vibrato_memory[SAMPLE_RATE_HZ];
static vibrato_t vibrato = {
    .num_samples = SAMPLE_RATE_HZ * 3 / 10,
    .delay_data = vibrato_memory,
    .delay_buf_length = SAMPLE_RATE_HZ,
    .dpw = 0,
    .inverse_sample_rate = (float) 1 / SAMPLE_RATE_HZ,
    .frequency = 2.5f,
    .sweep_width = 0.008f,
    .vibrato_waveform = SINE
};
static bitcrusher_t bitcrusher = {
    .bit_depth = 4,
};
/*
static int16_t delay_memory[SAMPLE_RATE_HZ];
static delay_fx_t delay = {
    .buffer = delay_memory,
    .buffer_len = SAMPLE_RATE_HZ,
    .delay_samples = SAMPLE_RATE_HZ * 3 / 10,   // 300ms delay
    .feedback = 0.4f,
    .mix = 0.35f,
};
*/

static effect_t chain[] = {
    {
        bitcrusher_process,
        &bitcrusher,
        false
    },
    /*{
        distortion_process, 
        &distortion, 
        false
    },*/ {
        tremolo_process, 
        &tremolo, 
        false
    }, {
        vibrato_process, 
        &vibrato, 
        false
    },
};
#define CHAIN_LENGTH (sizeof chain / sizeof chain[0])

void toggle_effect(uint8_t i) {
    //if (!chain[i].enabled && chain[i].state == &delay) {
    //    memset(delay_memory, 0, sizeof delay_memory); // prevents previous audio from being played from delay memory
    //    __dmb();
    //}

    chain[i].enabled = !chain[i].enabled;
}

/* ------------------------------------------------------------- */



// A helper function that converts a raw adc code to a float in the range -1 to 1. 
// Any DC bias is removed to center the signal at 0.
// Algorithm taken from https://embeddedrelated.com/showarticle/779.php, y = dc, alpha = 0.001, x = raw
static inline float adc_to_float(uint16_t raw) {
    static float dc = MIDSCALE; 
    dc += 0.001f * ((float)raw - dc);
    return ((float)raw - dc) * (1.0f / MIDSCALE);
}

// A helper function that converts a float to dac input code. 
// Clips any input value outside of the range -1 to 1.
static inline uint16_t float_to_dac(float x) {
    int32_t code = (int32_t)(x * MIDSCALE + MIDSCALE);
    if (code < 0) {
        code = 0;
    } else if (code > 4095) {
        code = 4095;
    }
    return (uint16_t)code;
}

// Contains the code that will run on core 1
static void audio_core() {
    // setup timer
    uint32_t ta1, ta2;
    const uint32_t DSP_PERIOD_US = 25;
    ta1 = timer_read();

    // dsp loop
    while(1) {
        ta2 = timer_read();
        if (timer_elapsed_us(ta1, ta2) > DSP_PERIOD_US) {
            // read sample, process effect, write to dac
            float sample = adc_to_float(adc_read());
            __dmb();
            sample = effects_process(chain, CHAIN_LENGTH, sample);
            write_dac4822(float_to_dac(sample));

            // check if core 0 needs anything from the adc
            if (aux_pending) {
                __dmb();
                adc_select_input(aux_input);
                aux_result = adc_read();
                adc_select_input(AUDIO_INPUT);
                __dmb();
                aux_pending = false;
            }
        }
    }
}

void dsp_start() {
    adc_init();
    adc_gpio_init(AUDIO_GPIO);
    adc_select_input(AUDIO_INPUT);

    multicore_launch_core1(audio_core);
}

uint16_t shared_adc_read(uint8_t input) {
    aux_input = input;
    __dmb();
    aux_pending = true;
    while (aux_pending) {
        tight_loop_contents();
    }
    __dmb();
    return aux_result;
}