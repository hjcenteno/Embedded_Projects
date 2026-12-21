/*
    Author: Henry Centeno
    Description:
        The display driver will act as a chip agnostic driver that simply takes in
        a global frame buffer. It will be written with using 16 bit cpnfigurations for
        the display chip and the communication's transfer. Each function that would draw
        on the screen just changes the groups of bytes that the user wishes to draw to. 
        Much of the inspiration for how the driver will work comes from raylib. This 
        function will not be responsible for sending the frame buffer through whatever 
        communication protocol that is needed to make the display work.

        The frame buffer sent will act as the global window context. Before using any of the functios,
        the display must have been defined.
*/

#ifndef DISPLAY_DRIVER_H 
#define DISPLAY_DRIVER_H

#include "common_includes/common_includes.h"

typedef struct font_style_t{
    const uint8_t *font;
    const uint8_t *charWidths;
    uint16_t color;
    uint16_t numCharacters;
    uint8_t padding;
    // uint8_t textSize;
} FontStyle;

int set_fontStyle(const FontStyle *style);

//set up the globals for the display driver, the internals will be private to the user
int set_display_window(const uint16_t height, const uint16_t width, uint16_t *fb, const uint16_t fb_len);
void set_display_fontStyle(const uint8_t textSize, const uint16_t color, const uint8_t *font);
void set_display_background(const uint16_t color);
void fill_display_background(const uint16_t idx, const uint16_t writeLen);

//drawing functions
void draw_pixel(const uint16_t x, const uint16_t y, const uint16_t color); //draw a single pixel at (x, y) with color
void draw_rectangle(const uint16_t x, const uint16_t y, const uint16_t length, const uint16_t width, const uint16_t color);
void draw_circle(const int16_t x, const int16_t y, const int16_t radius, const uint16_t color);
void draw_line(const uint16_t x1, const uint16_t y1, const uint16_t x2, const uint16_t y2, const uint16_t color);
void draw_triangle(
    int16_t x1, int16_t y1,
    int16_t x2, int16_t y2,
    int16_t x3, int16_t y3, const uint16_t color
);

#endif