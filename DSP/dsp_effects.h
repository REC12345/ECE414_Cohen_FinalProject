#ifndef DSP_EFFECTS
#define DSP_EFFECTS

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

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
// Distortion
typedef struct {
    float drive;    
    float level;    // 0 - 1
} distortion_t;

float distortion_process(float in, void *state);

// Tremolo
typedef struct {
    float rate_hz;  // tremolo speed
    float depth;    // 0 - 1
    float phase;
} tremolo_t;

float tremolo_process(float in, void *state);

// Delay
typedef struct {
    int16_t *buffer;        // delay memory
    size_t buffer_len;      
    size_t delay_samples;   // can't be greater than buffer length
    float feedback;         // 0 - 1
    float mix;              // 0 - 1
    size_t pos;             // current position in the buffer
} delay_fx_t;

float delay_process(float in, void *state);

#endif