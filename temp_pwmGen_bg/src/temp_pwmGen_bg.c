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
#define INITIAL_DC (50.0f)

int main(void){
    float freq = (float)INITIAL_FREQ;
    float dutyCycle = 56.378f;

    set_display_window(ST7735_HEIGHT, ST7735_WIDTH, st7735_FB, ST7735_DIM);
    set_display_background(COLOR_16BIT(117, 132, 135));
    // set_display_background(ST7735_BLUE);
    fill_display_background(0, ST7735_DIM);
    char buffer[255] = {0};
    Fixed freq_fixed = {0};
    Fixed dc_fixed = {0};
    float_to_fixed(freq, &freq_fixed);
    float_to_fixed(dutyCycle, &dc_fixed);

    freq_fixed.fraction = freq_fixed.fraction / 1000;
    dc_fixed.fraction = dc_fixed.fraction / 1000;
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
    set_fontStyle(&MINECRAFTIA_STYLE);
    draw_text(35, 16, buffer, bufSize);

    bufSize = (uint32_t)snprintf_(
        buffer, sizeof(buffer),
        "Frequency: %05ld.%.2lu\nDuty Cycle: %05ld.%.2lu",
        freq_fixed.whole, freq_fixed.fraction, dc_fixed.whole, dc_fixed.fraction
    );
    draw_text(3, 42, buffer, bufSize);
    spi_transmit_16bit(SPI1, st7735_FB, ST7735_DIM);
    disable_spi(SPI1);


    return 0;
}