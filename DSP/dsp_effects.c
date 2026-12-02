// ideas borrowed heavily from Audio Effects: Theory, Implementation, and Application

#include "dsp_effects.h"


// returns an LFO with a given phase and waveform
// taken from Audio Effects textbook
float lfo(float phase, int waveform) {
    switch(waveform) {
       case TRIANGLE:
            if(phase < 0.25f)
                return 0.5f + 2.0f*phase;
            else if(phase < 0.75f)
                return 1.0f - 2.0f*(phase - 0.25f);
            else
                return 2.0f*(phase-0.75f);
       case SQUARE:
            if(phase < 0.5f)
                return 1.0f;
            else
                return 0.0f;
       case SLOPED_SQUARE: // square wave with sloped edges
            if(phase < 0.48f)
                return 1.0f;
            else if(phase < 0.5f)
                return 1.0f - 50.0f*(phase - 0.48f);
            else if(phase < 0.98f)
                return 0.0f;
            else
                return 50.0f*(phase - 0.98f);
       case SINE: // sine wave (not recommended)
       default:
            return 0.5f + 0.5f*sinf(2.0 * M_PI * phase);
    }
}

float effects_process(const effect_t *chain, size_t count, float sample) {
    for (size_t i = 0; i < count; i++) {
        if (chain[i].enabled) {
            sample = chain[i].process(sample, chain[i].state);
        }
    }
    return sample;
}

float distortion_process(float raw_in, void *state) {
    const distortion_t *d = state;
    float in = raw_in * d->gain;
    float out;
     
    switch(d->distortion_type) {
        case(HARD_CLIPPING): {
            // Simple hard clipping
            const float threshold = 1.0f;
            if(in > threshold)
                out = threshold;
            else if(in < -threshold)
                out = -threshold;
            else
                out = in;
            }
        case SOFT_CLIPPING: {
            // Soft clipping based on quadratic function
            const float threshold1 = 1.0f/3.0f;
            const float threshold2 = 2.0f/3.0f;
            if(in > threshold2)
                out = 1.0f;
            else if(in > threshold1)
                out = (3.0f - (2.0f - 3.0f*in) * 
                            (2.0f - 3.0f*in))/3.0f;
            else if(in < -threshold2)
                out = -1.0f;
            else if(in < -threshold1)
                out = -(3.0f - (2.0f + 3.0f*in) * 
                            (2.0f + 3.0f*in))/3.0f;
            else
                out = 2.0f* in;
        }
        case SOFT_CLIPPING_EXP: {
            // Soft clipping based on exponential function
            if(in > 0)
                out = 1.0f - expf(-in);
            else
                out = -1.0f + expf(in);
        }
        case FULL_WAVE_RECTIFIER: {
            // Full-wave rectifier (absolute value)
            out = fabsf(in);
        }
        case HALF_WAVE_RECTIFIER: {
            // Half-wave rectifier
            if(in > 0)
                out = in;
            else
                out = 0;
        }
    }

    //float magnitude = x < 0.0f ? -x : x;
    //return d->level * (x / (1.0f + magnitude));

    return d->level * out;
}

float tremolo_process(float in, void *state) {
    tremolo_t *t = state;

    t->phase += t->frequency * (1.0f / SAMPLE_RATE_HZ);
    if (t->phase >= 1.0f) {
        t->phase -= 1.0f;
    }

    return in * (1.0f - t->depth * lfo(t->phase, t->tremolo_waveform));
}

float vibrato_process(float in, void *state) {
    vibrato_t *v = state;

    float interpolated_sample = 0.0f;
    
    // Recalculate the read pointer position with respect to the write pointer.
    float current_delay = v->sweep_width * (0.5f + 0.5f * lfo(v->phase, v->vibrato_waveform));
    
    // Subtract 3 samples to the delay pointer to make sure we have enough previous samples to interpolate with
    float dpr = fmodf(
        (float) v->dpw - (float)(current_delay * SAMPLE_RATE_HZ) + (float)v->delay_buf_length - 3.0f, 
        (float)v->delay_buf_length
    );

    // Use linear interpolation to read a fractional index into the buffer. 
    // Find the fraction by which the read pointer sits between two samples and use this to adjust weights of the samples
    float fraction = dpr - floorf(dpr);
    int previous_sample = (int)floorf(dpr);
    int nextSample = (previous_sample + 1) % v->delay_buf_length;
    interpolated_sample = fraction*v->delay_data[nextSample] + (1.0f-fraction)*v->delay_data[previous_sample];

    // Store the current information in the delay buffer.
    v->delay_data[v->dpw] = in;

    // Increment the write pointer at a constant rate. The read pointer will move at different rates depending 
    // on the settings of the LFO, the delay and the sweep width.
    if (++v->dpw >= v->delay_buf_length)
        v->dpw = 0;

    // Update the LFO phase, keeping it in the range 0-1
    v->phase += v->frequency*v->inverse_sample_rate;
    if(v->phase >= 1.0f)
        v->phase -= 1.0f;

    // Store the output sample in the buffer, replacing the 
    // input. In the vibrato effect, the delayed sample is 
    // the only component of the output (no mixing with the 
    // dry signal)
    return interpolated_sample;
}

// very noisy
float bitcrusher_process(float in, void *state) {
    bitcrusher_t *b = state;
    const float midscale = (float) powf(2, b->bit_depth) / 2;

    // convert to "digital" signal
    int32_t digital_in = (int32_t)(in * midscale + midscale);
    if (digital_in < 0) {
        digital_in = 0;
    } else if (digital_in > 2*midscale) {
        digital_in = 2*midscale;
    }

    // convert back to "analog" signal
    return ((float)digital_in - midscale) * (1.0f / midscale);
}

/*
float delay_process(float in, void *state) {
    delay_fx_t *d = state;

    size_t length = d->delay_samples;
    if (length < 1) {
        length = 1;
    }
    if (length > d->buffer_len) {
        length = d->buffer_len;
    }
    if (d->pos >= length) {
        d->pos = 0;
    }

    float echo = d->buffer[d->pos] * (1.0f / 32767.0f);

    float store = clampf(in + echo * d->feedback, -1.0f, 1.0f);
    d->buffer[d->pos] = (int16_t)(store * 32767.0f);

    if (++d->pos >= length) {
        d->pos = 0;
    }

    return in * (1.0f - d->mix) + echo * d->mix;
}
    */

