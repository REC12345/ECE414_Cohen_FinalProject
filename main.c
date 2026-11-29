#include <stdio.h>

#include "timer.h"
#include "UI/debounce_ts.h"
#include "UI/user_interface.h"
#include "DSP/dac4822.h"
#include "DSP/dsp_controller.h"

//#include "tests.c" // used for testing only


// initializes various modules used by the program
void initialize() {
    stdio_init_all();

    // initialize audio
    init_dac4822();
    dsp_start(); // audio is now working on its own

    // initialize touchscreen
    user_interface_init();
    debounce_ts_init();
}

int main(void) {
    initialize();

    // press coordinates
    uint16_t x;
    uint16_t y;

    // setup timer
    uint32_t ta1, ta2;
    const uint32_t TS_PERIOD_MS = 25;
    ta1 = timer_read();

    // main loop
    while(1) {
        ta2 = timer_read();
        if (timer_elapsed_ms(ta1, ta2) > TS_PERIOD_MS) {
            // tick functions
            debounce_ts_tick();

            // get button press, highlight selected button, toggle corresponding effect
            if (debounce_ts_pressed(&x, &y)) {
                toggle_effect(select_button(x, y));
            }

            ta1 = ta2;
        }
    }
}

