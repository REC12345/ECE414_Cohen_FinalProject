#ifndef DSP_EFFECTS
#define DSP_EFFECTS

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#define SAMPLE_RATE_HZ 40000

// Takes an input sample and the state of the effect and returns the sample processed by that effect
typedef float (*effect_fn)(float in, void *state);

typedef struct {
    effect_fn process;
    void *state;
    bool enabled;
} effect_t;

// Processes the effects in the given effect chain.
float effects_process(const effect_t *chain, size_t count, float sample);

// -------- Effects --------
// used by tremolo and vibrato
enum LFO_Waveform {
    TRIANGLE,
    SQUARE,
    SLOPED_SQUARE,
    SINE
};

// Distortion
enum Distortion_Type {
    HARD_CLIPPING,
    SOFT_CLIPPING,
    SOFT_CLIPPING_EXP,
    FULL_WAVE_RECTIFIER,
    HALF_WAVE_RECTIFIER
};
typedef struct {
    const float gain;     
    const float level;    // 0 - 1, helps make sure output isn't too loud
    const uint8_t distortion_type;
} distortion_t;

float distortion_process(float in, void *state);

// Tremolo
typedef struct {
    const float frequency;  // tremolo speed
    const float depth;      // 0 - 1
    float phase;
    const uint8_t tremolo_waveform;
} tremolo_t;

float tremolo_process(float in, void *state);

// Vibrato
typedef struct {
    const uint32_t num_samples;
    float *delay_data;
    const uint32_t delay_buf_length;
    int dpw;
    float phase;
    const float inverse_sample_rate;
    const float frequency; // vibrato speed
    const float sweep_width; // vibrato depth
    const uint8_t vibrato_waveform;
} vibrato_t;

float vibrato_process(float in, void *state);

// Bitcrusher - noisy (its a feature bc its "dithering")
typedef struct {
    const uint8_t bit_depth; // shouldn't be greater than 12 (no point as this is a bit reduction effect)
    const uint16_t sample_frequency;
} bitcrusher_t;

float bitcrusher_process(float in, void *state);


// Delay
/* 
typedef struct {
    int16_t *buffer;        // delay memory
    size_t buffer_len;      
    size_t delay_samples;   // can't be greater than buffer length
    float feedback;         // 0 - 1
    float mix;              // 0 - 1
    size_t pos;             // current position in the buffer
} delay_fx_t;

float delay_process(float in, void *state);
*/

#endif