/*
    Description:
        Runs the display driver on a PC and checks that it can draw anything
        without writing outside of the frame buffer. It does not check what the
        shapes look like.

        The driver indexes the frame buffer with a uint16_t, so a bad index can
        be at most 65535. The buffer here is made that big, but the driver is told
        it only has DIM pixels. Everything past DIM is a guard area that must
        never change.
*/

//uses: lib/devices/display_driver.c lib/fonts/minecraftia.c

#include <stdio.h>
#include <stdlib.h>
#include "check.h"
#include "devices/display_driver.h"
#include "fonts/minecraftia.h"

#define WIDTH (128u)
#define HEIGHT (160u)
#define DIM (WIDTH * HEIGHT)
#define FULL_SIZE (65536u)
#define GUARD (0xDEADu)
#define COLOR (0xF800u)
#define ROUNDS (20000)

static uint16_t fb[FULL_SIZE];

//random number between lo and hi inclusive
static int rnd(const int lo, const int hi){
    return lo + (rand() % (hi - lo + 1));
}

//true if nothing wrote past the end of the display
static bool guard_ok(void){
    for(uint32_t i = DIM; i < FULL_SIZE; i++){
        if(fb[i] != GUARD){
            return false;
        }
    }
    return true;
}

static void setup(void){
    for(uint32_t i = 0; i < FULL_SIZE; i++){
        fb[i] = GUARD;
    }
    set_display_window(HEIGHT, WIDTH, fb, DIM);
    set_display_background(0);
    fill_display_background(0, DIM);
    set_fontStyle(&MINECRAFTIA_STYLE);
}

static void test_setup(void){
    CHECK_EQ(set_display_window(HEIGHT, WIDTH, fb, DIM), 0);
    CHECK_EQ(set_fontStyle(&MINECRAFTIA_STYLE), 0);
    CHECK_EQ(set_display_window(HEIGHT, WIDTH, NULL, DIM), 1); //no frame buffer
    CHECK_EQ(set_fontStyle(NULL), 1);
}

static void test_random_shapes(void){
    setup();

    for(int i = 0; i < ROUNDS; i++){
        //on purpose, many of these are partly or fully off the screen
        const int a = rnd(-300, 300), b = rnd(-300, 300), c = rnd(-300, 300);
        const int d = rnd(-300, 300), e = rnd(-300, 300), f = rnd(-300, 300);
        const int shape = rnd(0, 4);

        switch(shape){
            case 0: draw_pixel((uint16_t)a, (uint16_t)b, COLOR); break;
            case 1: draw_rectangle((uint16_t)abs(a), (uint16_t)abs(b), (uint16_t)abs(c), (uint16_t)abs(d), COLOR); break;
            case 2: draw_circle((int16_t)a, (int16_t)b, (int16_t)rnd(0, 100), COLOR); break;
            case 3: draw_line((uint16_t)abs(a), (uint16_t)abs(b), (uint16_t)abs(c), (uint16_t)abs(d), COLOR); break;
            default: draw_triangle((int16_t)a, (int16_t)b, (int16_t)c, (int16_t)d, (int16_t)e, (int16_t)f, COLOR); break;
        }

        if(!guard_ok()){
            printf("  shape %d with a=%d b=%d c=%d d=%d e=%d f=%d\n", shape, a, b, c, d, e, f);
            break;
        }
    }
    CHECK(guard_ok());
}

static void test_random_text(void){
    setup();

    for(int i = 0; i < ROUNDS; i++){
        char text[64];
        const uint32_t len = (uint32_t)rnd(1, (int)sizeof(text));
        for(uint32_t j = 0; j < len; j++){
            text[j] = (char)rnd(0, 255); //includes characters the font does not have
        }

        const uint16_t x = (uint16_t)rnd(0, 300), y = (uint16_t)rnd(0, 300);
        draw_text(x, y, text, len);

        if(!guard_ok()){
            printf("  text of length %u at x=%u y=%u\n", (unsigned)len, x, y);
            break;
        }
    }
    CHECK(guard_ok());
}

//true if at least one pixel on the display has the color
static bool drew_something(void){
    for(uint32_t i = 0; i < DIM; i++){
        if(fb[i] == COLOR){
            return true;
        }
    }
    return false;
}

static void test_shapes_draw_something(void){
    setup(); draw_pixel(10, 10, COLOR);                       CHECK(drew_something());
    setup(); draw_rectangle(10, 10, 20, 20, COLOR);           CHECK(drew_something());
    setup(); draw_circle(60, 60, 20, COLOR);                  CHECK(drew_something());
    setup(); draw_line(10, 10, 100, 50, COLOR);               CHECK(drew_something());
    setup(); draw_triangle(50, 72, 73, 50, 100, 81, COLOR);   CHECK(drew_something());
}

static uint32_t fraction_of(const float number){
    Fixed out = {0};
    float_to_fixed(number, &out);
    return out.fraction;
}

//the fraction is always positive, the sign is carried by the whole number
static void test_float_to_fixed(void){
    CHECK_NEAR(fraction_of(0.0f), 0, 2);
    CHECK_NEAR(fraction_of(50.0f), 0, 2);
    CHECK_NEAR(fraction_of(12.25f), 25000, 2);
    CHECK_NEAR(fraction_of(99.9f), 90000, 2);
    CHECK_NEAR(fraction_of(-10.0f), 0, 2);
    CHECK_NEAR(fraction_of(-9.9f), 90000, 2);
}

int main(void){
    srand(1); //same "random" numbers every run, so a failure can be repeated

    test_setup();
    test_random_shapes();
    test_random_text();
    test_shapes_draw_something();
    test_float_to_fixed();

    return check_report();
}
