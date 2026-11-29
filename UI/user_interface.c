#include "user_interface.h"

#define BLACK 0x0000
#define DARKGREY 0x7BEF
#define WHITE 0xFFFF
#define GREENYELLOW 0xB7E0

// constants for basic ui
#define BUTTON_WIDTH 95
#define BUTTON_HEIGHT 95
#define BUTTON_SPACING 10
#define BUTTON_RADIUS 10
#define TEXT_SIZE 4

// variables that track the state of the buttons (on (1) or off (0))
bool B0 = false;
bool B1 = false;
bool B2 = false;


// a helper function that displays the basic user interface on the screen
void basic_ui() {
    // button 0
    tft_fillRoundRect(
        BUTTON_SPACING, BUTTON_SPACING,
        BUTTON_WIDTH, BUTTON_HEIGHT,
        BUTTON_RADIUS, (B0 ? GREENYELLOW : DARKGREY)
    );
    tft_drawChar(
        (BUTTON_WIDTH / 2) + BUTTON_SPACING - 2*TEXT_SIZE, 
        (BUTTON_HEIGHT / 2) + BUTTON_SPACING - 2*TEXT_SIZE,
        '1', BLACK, (B0 ? GREENYELLOW : DARKGREY), TEXT_SIZE
    );
    
    // button 1
    tft_fillRoundRect(
        BUTTON_SPACING, 2*BUTTON_SPACING + BUTTON_HEIGHT,
        BUTTON_WIDTH, BUTTON_HEIGHT,
        BUTTON_RADIUS, (B1 ? GREENYELLOW : DARKGREY)
    );
    tft_drawChar(
        (BUTTON_WIDTH / 2) + BUTTON_SPACING - 2*TEXT_SIZE, 
        ((2*BUTTON_SPACING + BUTTON_HEIGHT)) + (BUTTON_HEIGHT / 2) - 2*TEXT_SIZE,
        '2', BLACK, (B1 ? GREENYELLOW : DARKGREY), TEXT_SIZE
    );
    
    // button 2
    tft_fillRoundRect(
        BUTTON_SPACING, 3*BUTTON_SPACING + 2*BUTTON_HEIGHT,
        BUTTON_WIDTH, BUTTON_HEIGHT,
        BUTTON_RADIUS, (B2 ? GREENYELLOW : DARKGREY)
    );
    tft_drawChar(
        (BUTTON_WIDTH / 2) + BUTTON_SPACING - 2*TEXT_SIZE, 
        ((3*BUTTON_SPACING + 2*BUTTON_HEIGHT)) + (BUTTON_HEIGHT / 2) - 2*TEXT_SIZE,
        '3', BLACK, (B2 ? GREENYELLOW : DARKGREY), TEXT_SIZE
    );
}

void user_interface_init() {
    tft_init_hw();
    tft_begin();

    tft_fillScreen(BLACK);
    basic_ui();
}

int8_t select_button(uint16_t x, uint16_t y) {
    // check buttons
    if (x >= BUTTON_SPACING && x <= BUTTON_SPACING + BUTTON_WIDTH) {
        if (y >= 20 && y <= 80) {
            B0 = !B0;
            basic_ui();
            return 0;
        } else if (y >= 90 && y <= 150) {
            B1 = !B1;
            basic_ui();
            return 1;
        } else if (y >= 160 && y <= 220) {
            B2 = !B2;
            basic_ui();
            return 2;
        }
    }

    // return -1 if no button pressed
    return -1;
}

void debug_display(char* message) {
    // clear previous result
    tft_fillRect(115, 100, 100, 100, BLACK);

    // display new result
    tft_setCursor(115, 100);
    tft_setTextColor(WHITE);
    tft_setTextSize(3);
    tft_setTextWrap(false);
    tft_writeString(message);
}