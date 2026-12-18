/*
    Author: Henry Centeno
    Description:
*/

#include "display_driver.h"
#include "common_includes/common_includes.h"
#include <math.h>

#define MIN_CHAR_HEIGHT (9u) //minimum test size I plan to support

// static struct font_style_t{
//     uint16_t color;
//     uint8_t textSize;
//     uint8_t *font;
// } FontStyle;

static struct{
    uint16_t MAX_ROWS; //y axis
    uint16_t MAX_COLUMNS; //x axis
    uint16_t *fb;
    uint16_t fb_len;
    uint16_t bg_color;
} Display;

//global flag to state the the display has been defined
static bool display_defined = false;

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
void draw_lineLow(int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint32_t color){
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

void draw_linehigh(int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint32_t color){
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
    const int16_t x1, const int16_t y1,
    const int16_t x2, const int16_t y2,
    const int16_t x3, const int16_t y3, const uint16_t color
){
    //return if display ain't defined or if any points lie outside the bounds of the display
    if(
        (!display_defined) || (x1 > Display.MAX_COLUMNS) || (y1 > Display.MAX_ROWS) ||
        (x2 > Display.MAX_COLUMNS) || (y2 > Display.MAX_ROWS) ||
        (x3 > Display.MAX_COLUMNS) || (y3 > Display.MAX_ROWS)
    ){
        return;
    }

    //sort the points by the y coordinates to ensure that y1 <= y2 <= y3
    if(y1 > y2){
        swap(y1, y2);
        swap(x1, x2);
    }

    if(y2 > y3){
        swap(y2, y3);
        swap(x2, x3);
    }

    if(y1 > y3){
        swap(y1, y3);
        swap(x1, x3);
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

    //apply bresenham's algorithm here for the horizontal lines to draw the triangle
    int32_t xi12 = 1; //track how each x changes along the horizontal line
    int32_t xi23 = 1;
    int32_t xi13 = 1;
    
    //handle the horizontal lines
    if(dx12 < 0){
        xi12 = -1;
        dx12 = -dx12;
    }

    if(dx23 < 0){
        xi23 = -1;
        dx23 = -dx23;
    }

    if(dx13 < 0){
        xi13 = -1;
        dx13 = -dx13;
    }

    //define the discriminator for each line
    int32_t discriminator12 = (2 * dx12) - dy12;
    int32_t discriminator23 = (2 * dx23) - dy23;
    int32_t discriminator13 = (2 * dx13) - dy13;

    //the x that lies on the edges of the triangle
    int32_t x12 = x1;
    int32_t y12 = y1;
    int32_t x13 = x1;
    int32_t y13 = y1;
    int32_t x23 = x2;
    int32_t y23 = y2;

    //draw horizontal lines between for the top half
    for(int32_t i = y1; i <= y2; i++){
        if(x13 < x12){ //ensure that the starting point of the line is closest to (0, 0)
            draw_lineLow(x13, i, x12, i, color);
        }else{
            draw_lineLow(x12, i, x13, i, color);
        }

        if(discriminator12 > 0){
            x12 += xi12;
            discriminator12 += (2 * (dx12 - dy12));
        }else{
            discriminator12 += (2 * dx12);
        }

        if(discriminator13 > 0){
            x13 += xi13;
            discriminator13 += (2 * (dx13 - dy13));
        }else{
            discriminator13 += (2 * dx13);
        }
    }

    //draw horizontal lines between for the bottom half
    for(int32_t i = y2 + 1; i <= y3; i++){
        if(x13 < x23){ //ensure that the starting point of the line is closest to (0, 0)
            draw_lineLow(x13, i, x23, i, color);
        }else{
            draw_lineLow(x23, i, x13, i, color);
        }

        if(discriminator23 > 0){
            x23 += xi23;
            discriminator23 += (2 * (dx23 - dy23));
        }else{
            discriminator23 += (2 * dx23);
        }

        if(discriminator13 > 0){
            x13 += xi13;
            discriminator13 += (2 * (dx13 - dy13));
        }else{
            discriminator13 += (2 * dx13);
        }
    }
}
