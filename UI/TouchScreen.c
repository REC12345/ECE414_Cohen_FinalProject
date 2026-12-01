// modified for shared adc

// Updated for PIC32 by Matthew Watkins
// Updated for RP2040 by John Nestor

// Touch screen library with X Y and Z (pressure) readings as well
// as oversampling to avoid 'bouncing'
// (c) ladyada / adafruit
// Code under MIT License

#include "TouchScreen.h"
#include "../DSP/dsp_controller.h" // for access to the shared adc

// increase or decrease the touchscreen oversampling. This is a little different than you may think:
// 1 is no oversampling, whatever data we get is immediately returned
// 2 is double-sampling and we only return valid data if both points are the same
// 3+ uses insert sort to get the median value.
// Adafruit: We found 2 is precise yet not too slow so we suggest sticking with it!
// MWatkins: With parallel communication found 3 samples more reliable

#define NUMSAMPLES 3
#define SETTLE_US 20 // allows the panel voltage to settle after switching pins, prevents weird stuff from happening

#if (NUMSAMPLES > 2)
static void insert_sort(int array[], uint8_t size) {
    uint8_t j;
    int s; // was save

    int i;
    for (i = 1; i < size; i++) {
        s = array[i];
        for (j = i; j >= 1 && s < array[j - 1]; j--)
            array[j] = array[j - 1];
        array[j] = s;
    }
}
#endif

void setTSPoint(struct TSPoint * p, int16_t x0, int16_t y0, int16_t z0){
    p->x = x0;
    p->y = y0;
    p->z = z0;
}

// a helper function that drives the given pin
static void drive_pin(uint8_t pin, bool level) {
    gpio_init(pin);
    gpio_set_dir(pin, 1);
    gpio_put(pin, level);
}

void getPoint(struct TSPoint * p) {
    int x=0, y=0, z=0;
    int samples[NUMSAMPLES];
    uint8_t i, valid;
  
    valid = 1;
    // read the X position
    gpio_init(YMbit);
    gpio_set_dir(YMbit,false);  // set YM as input (high impedance
    adc_gpio_init(YPbit);       // set YP as analog input
    drive_pin(XPbit, 1);        // drive H on XP
    drive_pin(XMbit, 0);        // drive L on XM
    sleep_us(SETTLE_US);
  
    for (i=0; i<NUMSAMPLES; i++) {
        samples[i] = shared_adc_read(YPchan);
    }
#if NUMSAMPLES > 2
    insert_sort(samples, NUMSAMPLES);
#endif
#if NUMSAMPLES == 2
    if (samples[0] != samples[1]) { valid = 0; }
#endif
    x = (4095-samples[NUMSAMPLES/2]);


   // now read the y position
    gpio_init(XPbit);
    gpio_set_dir(XPbit,false);  // set XP as input (high impedance
    adc_gpio_init(XMbit);       // set XM as analog input
    drive_pin(YPbit, 1);        // drive H on YP
    drive_pin(YMbit, 0);        // drive L on YM
    sleep_us(SETTLE_US);
     
    for (i=0; i<NUMSAMPLES; i++) {
        samples[i] = shared_adc_read(XMchan);
    }

#if NUMSAMPLES > 2
    insert_sort(samples, NUMSAMPLES);
#endif
#if NUMSAMPLES == 2
    if (samples[0] != samples[1]) { valid = 0; }
#endif

    y = (4095-samples[NUMSAMPLES/2]);

    // Now read the "z" value
    drive_pin(XPbit, 0); // Set X+ to ground
    drive_pin(YMbit, 1); // Set Y- to VCC

    // Make X- and Y+ analog inputs
    adc_gpio_init(XMbit);  // set XM as analog input
    adc_gpio_init(YPbit);  // set YP as analog input 
    sleep_us(SETTLE_US);

    int z1 = shared_adc_read(XMchan);
    int z2 = shared_adc_read(YPchan);

    if (z1 == 0) {
        z = 0; // prevent division by zero
    } else if (RXPLATE != 0) {
        // now read the x 
        float rtouch;
        rtouch = z2;
        rtouch /= z1;
        rtouch -= 1;
        rtouch *= x;
        rtouch *= RXPLATE;
        rtouch /= 4096;
        if (rtouch > 32767.0f) z = 32767;
        else z = rtouch;
    } else {
        z = (4095-(z2-z1));
    }

    if (! valid) {
        z = 0;
    }

    setTSPoint(p, x, y, z);
}