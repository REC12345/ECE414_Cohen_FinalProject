#ifndef USER_INTERFACE
#define USER_INTERFACE

#include "TFTMaster.h"
#include "TouchScreen.h"

// initialize the touchscreen, draw the background for the display
// assumes adc_init() has already been called
void user_interface_init();

// returns the button corresponding to the given coordinates
// toggles the highlight of the pressed button
int8_t select_button(uint16_t x, uint16_t y);

// for debugging only: display text on the screen
void debug_display(char *message);

#endif