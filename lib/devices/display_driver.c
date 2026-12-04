/*
    Author: Henry Centeno
    Description:
*/

#include "display_driver.h"

#define MIN_CHAR_HEIGHT (9u) //minimum test size I plan to support

static struct font_style_t{
    uint16_t color;
    uint8_t textSize;
    uint8_t *font;
} FontStyle;

static struct{
    uint16_t MAX_ROWS;
    uint16_t MAX_WIDTH;
    uint16_t *fb;
} Display;

//global flag to state the the display has been defined
static bool display_defined = false;

