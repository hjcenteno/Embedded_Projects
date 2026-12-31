/*
    Author: Henry Centeno
    Description:
        The purpose of this project is to test what the output of drawing the stuff will be

    Version 0.2:
        This version relies entirely on the cpu to do everything at first.
        Working on displaying the values on the display
*/

#include "common_includes/common_includes.h"
#include "devices/knobs.h"
#include "devices/display_driver.h"
#include "devices/st7735s.h"
#include "spi_driver/spi_driver.h"
#include "stm32g474xx.h"
#include "system_time/timx_utils.h"
#include "printf/printf.h"
#include "fonts/minecraftia.h"
#include "dma_driver/dma_driver.h"
#include "uart_driver/lpuart_driver.h"

#define FREQ_STEP (10.0f)
#define MAX_FREQ_STEP (100.0f)
#define MIN_FREQ_STEP (-100.0f)
#define MIN_FREQ (1.0f)
#define MAX_FREQ (10000.0f)
#define INITIAL_FREQ (1000u)

#define DC_STEP (0.1f) //how much each turn of the knob adds to the dc
#define MAX_DC_STEP (10.0f)
#define MIN_DC_STEP (-10.0f)
#define INITIAL_DC (25.0f)

int main(void){
    float freqStep = FREQ_STEP;
    float dcStep = DC_STEP;
    float freq = (float)INITIAL_FREQ;
    float dutyCycle = INITIAL_DC;

    set_display_window(ST7735_HEIGHT, ST7735_WIDTH, st7735_FB, ST7735_DIM);
    set_display_background(COLOR_16BIT(117, 132, 135));
    // set_display_background(ST7735_BLUE);
    fill_display_background(0, ST7735_DIM);
    char buffer[255] = {0};
    Fixed freq_fixed = {0};
    Fixed dc_fixed = {0};
    Fixed freqStep_fixed = {0};
    Fixed dcStep_fixed = {0};
    float_to_fixed(freq, &freq_fixed);
    float_to_fixed(dutyCycle, &dc_fixed);
    float_to_fixed(freqStep, &freqStep_fixed);
    float_to_fixed(dcStep, &dcStep_fixed);
    freq_fixed.fraction = freq_fixed.fraction / 1000; //2 point precision
    dc_fixed.fraction = dc_fixed.fraction / 1000;
    freqStep_fixed.fraction = freqStep_fixed.fraction / 1000; //2 point precision
    dcStep_fixed.fraction = dcStep_fixed.fraction / 1000;

    uint32_t bufSize = (uint32_t)snprintf_(
        buffer, sizeof(buffer),
        "Pulse Width Signal"
    );
    set_fontStyle(&MINECRAFTIA_STYLE);
    draw_text(20, 3, buffer, bufSize);
    
    bufSize = (uint32_t)snprintf_(
        buffer, sizeof(buffer),
        "generator"
    );
    draw_text(35, 16, buffer, bufSize);

    uint32_t timARR = INITIAL_FREQ;
    uint32_t timCCR = (uint32_t)((dutyCycle * .01f) * freq);
    
    //print the main information
    bufSize = (uint32_t)snprintf_(
        buffer, sizeof(buffer),
        "Frequency: %05ld.%.2lu\nDuty Cycle: %05ld.%.2lu",
        freq_fixed.whole, freq_fixed.fraction, dc_fixed.whole, dc_fixed.fraction
    );
    draw_text(3, 35, buffer, bufSize);

    //print the step buffer
    bufSize = (uint32_t)snprintf_(
        buffer, sizeof(buffer),
        "Frequency step:\n%05ld.%.2lu\nDuty Cycle Step:\n%05ld.%02lu",
        freqStep_fixed.whole, freqStep_fixed.fraction, 
        dcStep_fixed.whole, dcStep_fixed.fraction
    );
    draw_text(3, 60, buffer, bufSize);

    //print the tim information
    bufSize = (uint32_t)snprintf_(
        buffer, sizeof(buffer),
        "TimX->ARR: %lu\nTimX->CCRx: %lu",
        timARR, timCCR
    );
    draw_text(3, 110, buffer, bufSize);

    //drawing the signal here
    /*
        steps to drawing the signal:
        *get the horizontal lengths of how long the signal is on and off
        draw the "on" line
        draw a vertical line to show the edge of the signal
        draw the "off" line
        repeat how ever necessary
    */
    uint16_t horSignalLen_high = (uint16_t)(ST7735_WIDTH * dutyCycle * 0.01f); //when the signal is on
    constexpr uint32_t verSignalHeight_px = 15;
    draw_line(0, 140, horSignalLen_high, 140, ST7735_BLACK);
    draw_line(horSignalLen_high, 140, horSignalLen_high, 140 + verSignalHeight_px, ST7735_BLACK);
    draw_line(horSignalLen_high, 140 + verSignalHeight_px, ST7735_WIDTH - 1, 140 + verSignalHeight_px, ST7735_BLACK);

    spi_transmit_16bit(SPI1, st7735_FB, ST7735_DIM);
    disable_spi(SPI1);

    return 0;
}