

#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "hardware/adc.h"
#include "hardware/clocks.h"
#include "hardware/pwm.h"
#include "hardware/sync.h"

#include "dsp_controller.h"
#include "dac4822.h"
#include "dsp_effects.h"

#define AUDIO_GPIO     28          /* GPIO28 = ADC input 2 */
#define AUDIO_INPUT    2
#define PACER_SLICE 7
#define MIDSCALE     2048.0f

static volatile bool aux_pending;
static volatile uint16_t aux_input;
static volatile uint16_t aux_result;

/* ---------------- Effect Settings ---------------- */

static distortion_t distortion = { .drive = 5.0f, .level = 0.8f };
static tremolo_t    tremolo    = { .rate_hz = 5.0f, .depth = 0.6f };
/* 1 second of echo memory = 80 KB of RAM. */
static int16_t      echo_memory[SAMPLE_RATE_HZ];
static delay_fx_t   echo       = {
    .buffer = echo_memory,
    .buffer_len = SAMPLE_RATE_HZ,
    .delay_samples = SAMPLE_RATE_HZ * 3 / 10,   /* 300 ms */
    .feedback = 0.4f,
    .mix = 0.35f,
};

/* Signal flows top to bottom. All disabled = clean passthrough. */
static effect_t chain[] = {
    { distortion_process, &distortion, false },
    { tremolo_process,    &tremolo,    false },
    { delay_process,      &echo,       false },
};

#define CHAIN_LENGTH (sizeof chain / sizeof chain[0])

void toggle_effect(int i) {
    /* Don't replay stale audio when the echo is switched back on. */
    if (!chain[i].enabled && chain[i].state == &echo) { // do this for any future echo effect
        memset(echo_memory, 0, sizeof echo_memory);
    }
    chain[i].enabled = !chain[i].enabled;
}

/* ------------------------------------------------------------- */




/* Raw ADC code (0..4095) -> float (-1..+1), with the DC bias removed. */
static inline float adc_to_float(uint16_t raw)
{
    static float dc = MIDSCALE;
    dc += 0.001f * ((float)raw - dc);   /* tracks bias, ~6 Hz high-pass */
    return ((float)raw - dc) * (1.0f / MIDSCALE);
}

/* Float (-1..+1) -> DAC code (0..4095), clipping anything out of range. */
static inline uint16_t float_to_dac(float x)
{
    int32_t code = (int32_t)(x * MIDSCALE + MIDSCALE);
    if (code < 0)    code = 0;
    if (code > 4095) code = 4095;
    return (uint16_t)code;
}

static void audio_core() {
    const uint32_t tick = 1u << PACER_SLICE;

    /* A PWM counter that wraps once per sample period. */
    pwm_config cfg = pwm_get_default_config();
    pwm_config_set_wrap(&cfg, clock_get_hz(clk_sys) / SAMPLE_RATE_HZ - 1);
    pwm_init(PACER_SLICE, &cfg, true);
    pwm_clear_irq(PACER_SLICE);

    while (true) {
        while (!(pwm_hw->intr & tick)) {
            tight_loop_contents();
        }
        pwm_clear_irq(PACER_SLICE);

        float sample = adc_to_float(adc_read());
        __dmb();    /* pick up setting changes made by core 0 */
        sample = effects_process(chain, CHAIN_LENGTH, sample);
        write_dac4822(float_to_dac(sample));

        /* Use the spare time to serve core 0, then go straight back to
         * the audio input so it has time to settle before the next tick. */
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

void dsp_start() {
    adc_init();
    adc_gpio_init(AUDIO_GPIO);
    adc_select_input(AUDIO_INPUT);

    multicore_launch_core1(audio_core);
}

uint16_t shared_adc_read(uint16_t input) {
    aux_input = input;
    __dmb();
    aux_pending = true;
    while (aux_pending) {
        tight_loop_contents();
    }
    __dmb();
    return aux_result;
}