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


#define COLOR_16BIT_BLACK (0x0000u)
#define COLOR_16BIT_BLUE (0x001Fu)
#define COLOR_16BIT_RED (0xF800u)
#define COLOR_16BIT_GREEN (0x07E0u)
#define COLOR_16BIT_CYAN (0x07FFu)
#define COLOR_16BIT_MAGENTA (0xF81Fu)
#define COLOR_16BIT_YELLOW (0xFFE0u)
#define COLOR_16BIT_WHITE (0xFFFFu)
#define COLOR_16BIT(r, g, b) ((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | (((b) & 0xF8) >> 3))

typedef struct font_style_t{
    const uint8_t *font; //pointer to the bitmap of the font
    const uint8_t *charWidths; //array of each character's width
    uint16_t color; //color the text will be written in 
    uint16_t numCharacters; //number of glyphs in the fonts
    uint8_t padding; //spacing around the characters but not between them
    uint8_t charHeight; //number of bytes per character
    char firstChar;
    char lastChar;
    // uint8_t textSize;
} FontStyle;

typedef struct fixed_t{
    int32_t whole;
    uint32_t fraction;
}Fixed;

int set_fontStyle(const FontStyle *style);
int float_to_fixed(float toBeFixed, Fixed *beenFixed); 

//set up the globals for the display driver, the internals will be private to the user
int set_display_window(const uint16_t height, const uint16_t width, uint16_t *fb, const uint16_t fb_len);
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

void draw_text(const uint16_t x, const uint16_t y, const char* buffer, const uint32_t bufSize);

#endif