/*
    Author: Henry Centeno
    Description:
*/

#include "display_driver.h"

#define MIN_CHAR_HEIGHT (9u) //minimum test size I plan to support

// static struct font_style_t{
//     uint16_t color;
//     uint8_t textSize;
//     uint8_t *font;
// } FontStyle;

static struct{
    uint16_t MAX_ROWS;
    uint16_t MAX_COLUMNS;
    uint16_t *fb;
    uint16_t fb_len;
    uint16_t bg_color;
} Display;

//global flag to state the the display has been defined
static bool display_defined = false;

//this will set the window's max rows and columns and the frame buffer it should write to 
int set_display_window(const uint16_t height, const uint16_t width, uint16_t *fb, const uint16_t fb_len){
    /*
        fail if there is no frame buffer, height or width are 0, and 
        if the area of the wanted window is greater than the lenght of
        the frame buffer.
    */
    if(
        (fb == NULL) || (height == 0) || 
        (width == 0) || ((height * width) > fb_len)
    ){ //error checking args
        return 1;
    }

    //set the member variables of the Display
    Display.MAX_ROWS = height;
    Display.MAX_COLUMNS = width;
    Display.fb = fb;
    Display.fb_len = fb_len;
    display_defined = true;

    return 0;
}

//set the display background color and fill the frame buffer with that color
void set_display_background(const uint16_t color){
    if(!display_defined){
        return; //display has not been defined
    }

    Display.bg_color = color;
    const uint16_t fb_len = Display.fb_len; //take a note of the display's fb len
    uint16_t *const fb = Display.fb; //the pointer can't be change, but its contents can

    //set eacj pixel to be the color specified
    for(uint16_t pixel_idx = 0; pixel_idx < fb_len; pixel_idx++){
        fb[pixel_idx] = color;
    }
}