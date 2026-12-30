/*
    Author: Henry Centeno
    Description:
*/

#include "display_driver.h"
#include "common_includes/common_includes.h"
#include <math.h>

#define MIN_CHAR_HEIGHT (9u) //minimum test size I plan to support

static FontStyle GLOBAL_SYTLE;

static struct{
    uint16_t *fb;
    uint16_t MAX_ROWS; //y axis
    uint16_t MAX_COLUMNS; //x axis
    uint16_t fb_len;
    uint16_t bg_color;
} Display;

//global flag to state the the display has been defined
static bool display_defined = false;
static bool font_defined = false;

/*
    this will set the window's max rows and columns and the frame buffer it should write to.
    The height becomes the Y axis and width becomes the x axis, this is relative to the orientation of the display
*/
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

//set the display background color
void set_display_background(const uint16_t color){
    if(!display_defined){
        return; //display has not been defined
    }

    Display.bg_color = color;
}

/*
    fills each pixel with the background color after the display is defined. 
    important to note that for dma transmission, this function will write to 
    the frame buffer. 
    
    The function will write starting from the idx for writeLen times.
*/
void fill_display_background(const uint16_t idx, const uint16_t writeLen){
    //return if the display is not defined, or the write len succeeds the length of the frame buffer
    if((!display_defined) || (writeLen > Display.fb_len)){
        return;
    }
    
    uint16_t *const fb = Display.fb; //the pointer can't be change, but its contents can
    const uint16_t color = Display.bg_color;

    //set each pixel to be the color specified
    for(uint16_t pixel_idx = idx; pixel_idx < writeLen; pixel_idx++){
        fb[pixel_idx] = color;
    }
}

//draws a single pixel at the x and y coordinate with the given color
void draw_pixel(const uint16_t x, const uint16_t y, const uint16_t color){
    //return if the display ain't defined, the x is greater than the max columns, or y is greater than the max rows
    if((!display_defined) || (x >= Display.MAX_COLUMNS) || (y >= Display.MAX_ROWS)){
        return;
    }

    uint16_t *const fb = Display.fb;
    uint16_t pixelIdx = (uint16_t)(y * Display.MAX_COLUMNS + x); //going to the exact pixel
    fb[pixelIdx] = color;
}

/*
    This functions will draw a rectangle from x and y as the top left corner.
    -length is how long the rectangle will be in the x axis
    -width is how long the rectangle will be in the y axis
*/
void draw_rectangle(const uint16_t x, const uint16_t y, const uint16_t length, const uint16_t width, const uint16_t color){
    //return if the display ain't defined, or if the function won't be able to draw the rectangle
    if((!display_defined) || (x > (Display.MAX_COLUMNS - length) || (y > (Display.MAX_ROWS - width)))){
        return;
    }

    //get a note of the display buffer
    uint16_t *const fb = Display.fb;
    const uint16_t MAX_COLS = Display.MAX_COLUMNS;

    //draws row by row
    for(uint16_t row = y; row < (width + y); row++){
        for(uint16_t col = x; col < (length + x); col++){
            uint16_t pixelIdx = (uint16_t)(row * MAX_COLS + col);
            fb[pixelIdx] = color;
        }
    }
}

/*
    Draws a circle with its center at x, y with the given radius.
    algorithm stems from https://dev.to/sjmulder/circle-drawing-algorithm-in-c-4057
    with modification for my use case. Unlike the other draws, I will allow for partial 
    drawing since it uses a condition to draw the pixel anyways.
*/
void draw_circle(const int16_t x, const int16_t y, const int16_t radius, const uint16_t color){
    //return if the display aint true, and the center does not lie within the display
    if((!display_defined) || (x >= Display.MAX_COLUMNS) || (y >= Display.MAX_ROWS)){
        return;
    }

    //get a note of the display's variables
    uint16_t *const fb = Display.fb;
    const uint16_t MAX_COLS = Display.MAX_COLUMNS;
    const uint16_t MAX_ROWS = Display.MAX_ROWS;
    
    //using the algorithm by sjmulder, we just need to write 1/4 of the circle
    //then mirror it for the other quadrants
    for(int16_t row = 0; row < radius; row++){
        for(int16_t col = 0; col < radius; col++){
            //drawing until we hit the edge of the circle
            if(((row * row) + (col * col)) > (radius * radius)){
                break;
            }

            //the pixels to be drawn in each quadrant of the circle
            uint16_t right = (uint16_t)(((y + row) * MAX_COLS) + (x + col));
            uint16_t left = (uint16_t)(((y + row) * MAX_COLS) + (x - col));
            uint16_t up = (uint16_t)(((y - row) * MAX_COLS) + (x + col));
            uint16_t down = (uint16_t)(((y - row) * MAX_COLS) + (x - col));

            //check the indeces to ensure it is in range before writing in the buffer
            if((((uint16_t)(y + row) < MAX_ROWS)) && ((uint16_t)(x + col) < MAX_COLS)){
                fb[right] = color;
            }

            if((((uint16_t)(y + row) < MAX_ROWS)) && ((uint16_t)(x - col) < MAX_COLS)){
                fb[left] = color;
            }
            
            if((((uint16_t)(y - row) < MAX_ROWS)) && ((uint16_t)(x + col) < MAX_COLS)){
                fb[up] = color;
            }

            if((((uint16_t)(y - row) < MAX_ROWS)) && ((uint16_t)(x - col) < MAX_COLS)){
                fb[down] = color;
            }
        }
    }
}

//private helper functions for Bresenham's line algorithm
static void draw_lineLow(int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint32_t color){
    //since this private, no need to check the display is defined since those cases are handled by the caller
    int32_t dx = x2 - x1; //made signed to handle positive or negative slopes between 0 and -1
    int32_t dy = y2 - y1; //find the point closest to the top
    int32_t yi = 1;

    if(dy < 0){
        yi = -1;
        dy = -dy;
    }

    int32_t discriminator = (2 * dy) - dx;

    //get the display variables
    uint16_t *const fb = Display.fb;
    const uint16_t MAX_COLS = Display.MAX_COLUMNS;

    for(int32_t pixelX = x1; pixelX <= x2; pixelX++){
        uint16_t pixelIdx = (uint16_t)(y1 * MAX_COLS + pixelX);
        fb[pixelIdx] = (uint16_t)color;

        if(discriminator > 0){
            y1 += yi;
            discriminator += (2 * (dy - dx));
        }else{
            discriminator += (2 * dy);
        }
    }
}

static void draw_linehigh(int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint32_t color){
    int32_t dx = x2 - x1; //made signed to handle steep positive or negative slopes
    int32_t dy = y2 - y1;
    int32_t xi = 1;

    //swap the x and y axis for the steep slopes
    if(dx < 0){
        xi = -1;
        dx = -dx;
    }

    int32_t discriminator = (2 * dx) - dy;

    //get the display variables
    uint16_t *const fb = Display.fb;
    const uint16_t MAX_COLS = Display.MAX_COLUMNS;

    for(int32_t pixelY = y1; pixelY <= y2; pixelY++){
        uint16_t pixelIdx = (uint16_t)(pixelY * MAX_COLS + x1);
        fb[pixelIdx] = (uint16_t)color;
        
        if(discriminator > 0){
            x1 += xi;
            discriminator += (2 * (dx - dy));
        }else{
            discriminator += (2 * dx);
        }
    }
}

//private function for the displauy driver
//this function just writes the horizontal line in the framebuffer, much faster than drawLine.
static void draw_lineHorizontal(uint32_t x1, uint32_t y, uint32_t x2, uint16_t color){
    //since this is a private helper, display is assumed to be defined
    const uint16_t MAX_ROWS = Display.MAX_ROWS;
    const uint16_t MAX_COLS = Display.MAX_COLUMNS;
    uint16_t *const fb = Display.fb;

    //check if the points are out of bounds of the display driver
    if((y >= MAX_ROWS) || (x1 >= MAX_COLS) || (x2 >= MAX_COLS)){
        return;
    }

    for(uint32_t i = x1; i <= x2; i++){
        uint16_t pixelIdx = (uint16_t)((y * MAX_COLS) + i);
        fb[pixelIdx] = color;
    }
}

/*
    Draws a line between the two specified points with the specified color.
    The points must lie within the bounds of the display.
    The algorithm used for drawing the line comes from  Bresenham's line algorithm
    as I wish to avoid using floating point arithmetic
    *https://en.wikipedia.org/wiki/Bresenham's_line_algorithm
*/
void draw_line(const uint16_t x1, const uint16_t y1, const uint16_t x2, const uint16_t y2, const uint16_t color){
    //return if the display aint defined or if any point is outside the display's bound
    if(
        (!display_defined) ||
        (x1 >= Display.MAX_COLUMNS) || (x2 >= Display.MAX_COLUMNS) ||
        (y1 >= Display.MAX_ROWS) || (y2 >= Display.MAX_ROWS)
    ){
        return;
    }

    //get a note of the display
    // uint16_t *const fb = Display.fb;
    // const uint16_t MAX_COLS = Display.MAX_COLUMNS;

    //set up the variables from the algorithm
    uint16_t dx = (uint16_t)abs(x2 - x1); //casting between uint and int is a known behavior
    uint16_t dy = (uint16_t)abs(y2 - y1);

    //follow the algorithm for plotLine in the wiki
    if(dy < dx){
        if(x1 > x2){
            draw_lineLow(x2, y2, x1, y1, color);
        }else{
            draw_lineLow(x1, y1, x2, y2, color);
        }
    }else{
        if(y1 > y2){
            draw_linehigh(x2, y2, x1, y1, color);            
        }else{
            draw_linehigh(x1, y1, x2, y2, color);                
        }
    }
}

/*
    Draws a triangle between the three points specified filled with the color.
    This again will be allow for cutoff for the triangle similar to the circle
*/
void draw_triangle(
    int16_t x1, int16_t y1,
    int16_t x2, int16_t y2,
    int16_t x3, int16_t y3, const uint16_t color
){
    //return if there's no display to draw to
    if(!display_defined){
        return;
    }

    int32_t MAX_COLS = Display.MAX_COLUMNS;

    //sort the points by the y coordinates to ensure that y1 <= y2 <= y3
    if(y1 > y2){
        SWAP_LIGHT(y1, y2);
        SWAP_LIGHT(x1, x2);
    }

    if(y2 > y3){
        SWAP_LIGHT(y2, y3);
        SWAP_LIGHT(x2, x3);
    }

    if(y1 > y2){
        SWAP_LIGHT(y1, y2);
        SWAP_LIGHT(x1, x2);
    }

    if(y1 == y3){ //not a triangle
        return; //non triangles not allowed
    }


    /*
        To draw the triangle, split the triangle in a top and bottom half because
        the line for (x1, y1) to (x2, y2) differs from the line (x2, y2) to (x3, y3),
        but both lines draw to the line for (x1, y1) to (x3, y3).
    */

    //define the lines of the triangles
    int32_t dy12 = y2 - y1; //storing in int32 to avoid the narrowing conversion bugs
    int32_t dx12 = x2 - x1;
    int32_t dy23 = y3 - y2;
    int32_t dx23 = x3 - x2;
    int32_t dy13 = y3 - y1;
    int32_t dx13 = x3 - x1;


    //draw horizontal lines between for the top half
    for(int32_t i = y1; i < y2; i++){
        //get the next x following the equation:
        //x = (y - b) * (dx / dy)
        int32_t x12 = x1 + ((dx12 * (i - y1)) / dy12);
        int32_t x13 = x1 + ((dx13 * (i - y1)) / dy13);
        
        if(((x12 < 0) && (x13 < 0)) || ((x12 >= MAX_COLS) && (x13 >= MAX_COLS))){
            continue; //whole row is off the left or right side
        }

        x12 = CLAMP(0, x12, MAX_COLS - 1);
        x13 = CLAMP(0, x13, MAX_COLS - 1);

        if(x13 < x12){ //ensure that the starting point of the line is closest to (0, 0)
            draw_lineHorizontal((uint32_t)x13, (uint32_t)i, (uint32_t)x12, color);
        }else{
            draw_lineHorizontal((uint32_t)x12, (uint32_t)i, (uint32_t)x13, color);
        }

    }

    //draw horizontal lines between for the bottom half
    for(int32_t i = y2; i <= y3; i++){
        //get the next x following the equation:
        //x = (y - b) * (dx / dy)
        int32_t x23 = (dy23 > 0) ? (x2 + ((dx23 * (i - y2)) / dy23)) : x3;
        int32_t x13 = x1 + ((dx13 * (i - y1)) / dy13);

        if(((x23 < 0) && (x13 < 0)) || ((x23 >= MAX_COLS) && (x13 >= MAX_COLS))){
            continue; //whole row is off the left or right side
        }

        x23 = CLAMP(0, x23, MAX_COLS - 1);
        x13 = CLAMP(0, x13, MAX_COLS - 1);

        if(x13 < x23){ //ensure that the starting point of the line is closest to (0, 0)
            draw_lineHorizontal((uint32_t)x13, (uint32_t)i, (uint32_t)x23, color);
        }else{
            draw_lineHorizontal((uint32_t)x23, (uint32_t)i, (uint32_t)x13, color);
        }
    }
}

/*
    sets the persistent style for displaying text.
    returns 1 on failure, 0 on success
*/
int set_fontStyle(const FontStyle *style){
    if(style == NULL){ 
        return 1; //error check
    }

    //check if the pointers set are null
    if(
        (style->font == NULL) || (style->charWidths == NULL) || 
        (style->charHeight == 0) || (style->numCharacters == 0) || 
        (style->padding >= Display.MAX_COLUMNS) || (style->charHeight >= Display.MAX_ROWS) || 
        (style->padding == 0)
    ){
        return 1;
    }

    //set the style
    GLOBAL_SYTLE = *style;

    font_defined = true; //allow for the text rendering functions to work
    return 0;
}

//draw an individual character
static void draw_char(uint16_t x, uint16_t y, const char c){
    //unloading the style to avoid reloading them
    uint8_t charHeight = GLOBAL_SYTLE.charHeight;
    const uint8_t *charWidths = GLOBAL_SYTLE.charWidths;
    const uint8_t *font = GLOBAL_SYTLE.font;
    char firstChar = GLOBAL_SYTLE.firstChar;
    uint8_t fontIdx = (uint8_t)(c - firstChar);

    if((x > (Display.MAX_COLUMNS - charWidths[fontIdx])) || (y > (Display.MAX_ROWS - charHeight))){
        return; //can't draw the character
    }

    //get the glyph in the font
    const uint8_t *glyph = font + (fontIdx * charHeight);
    for(uint8_t i = 0; i < charHeight; i++){
        uint8_t glyphMask = glyph[i];
        uint8_t charWidth = charWidths[fontIdx];
        for(uint8_t j = 0; j < charWidth; j++){
            uint16_t color = (glyphMask & (0x80u >> j)) ? GLOBAL_SYTLE.color : Display.bg_color;
            draw_pixel((uint16_t)(x + j), (uint16_t)(y + i), color);
        }
    }
}

/*
    The function just draws whatever is set in the character buffer continuously until
    there is no more space to write to on the display or has exhausted the entire buffer.
    The x and y is treated similar to drawing a rectangle, but for the first character.
    Subsequent characters in the buffer will then be drawn depending on the style.
*/
void draw_text(const uint16_t x, const uint16_t y, const char* buffer, const uint32_t bufSize){
    if(!font_defined || (buffer == NULL) || (bufSize == 0)){
        return; //error checking
    }

    /*
        I imagine this function working similar to a type writer where the typer keeps
        typing, and the typewriter automatically goes to the next line. 
    */
    //unloading the style to avoid reloading them
    uint8_t charHeight = GLOBAL_SYTLE.charHeight;
    const uint8_t *charWidths = GLOBAL_SYTLE.charWidths;
    uint16_t MAX_COLS = Display.MAX_COLUMNS;
    uint16_t MAX_ROWS = Display.MAX_ROWS;
    char firstChar = GLOBAL_SYTLE.firstChar;
    char lastChar = GLOBAL_SYTLE.lastChar;

    uint32_t charX = x;
    uint32_t charY = y;
    for(uint32_t i = 0; i < bufSize; i++){
        char c = buffer[i];

        //handle the special characters
        switch(c){
            case '\0':
                return;
            
            case '\n':
                //do the thing that typewriters do when it moves its cursor
                charY += (uint32_t)(charHeight + GLOBAL_SYTLE.padding);
                charX = x;
                continue;
            default:
                break;
        }

        if((c < firstChar) || (c > lastChar)){
            c = '?'; //what is that char?
        }
        
        //now get the index of the character in the font
        uint8_t fontIdx = (uint8_t)(c - firstChar);
        uint8_t charWidth = charWidths[fontIdx];

        if(MAX_COLS < (charWidth + charX)){
            //do the thing that typewriters do when it moves its cursor
            charY += (uint32_t)(charHeight + GLOBAL_SYTLE.padding);
            charX = x;
        }

        if(MAX_ROWS < charY){
            break;
        }

        draw_char((uint16_t)charX, (uint16_t)charY, c);
        charX += charWidth;
    }
}

/*
    converts the passed in floats to become the fixed representation of the number.
    If the float is to big to be drawn to the screen, just send that number through some
    other protocol. The MAX precision supported is 5 points, so deal with it
*/
int float_to_fixed(float toBeFixed, Fixed *beenFixed){
    //to get the fraction, the whole must disappear    
    int32_t whole = (int32_t)toBeFixed;
    float fraction = fabsf(toBeFixed  - (float)whole);
    beenFixed->whole = whole;
    beenFixed->fraction = (uint32_t)(fraction * 100000);
    
    return 0;
}