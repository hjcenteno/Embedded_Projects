/*
    Author: Henry Centeno
    Description:
        The purpose of this project is to see how the frequency and duty cycle affect the
        pwm signal. The inspiration of this project came from pwm_test where Iw as playing around
        with the values, so this project will let me play with those values with ky 040 ec11 rotary
        encodes. The values of the signal will be displayed on a tft 160 x 128 display in 16bit color
        through SPI. 

    Version 0.1:
        This version relies entirely on the cpu to do everything at first.
        Going to have it send the values through UART first and the display to have
        some background

    Display:
    Components | pin | peripheral
        cs | d10 | pb6
        reset | d12 | pa6
        a0 | d9 | pc7
        sda | d11  | pa7
        sck | d13 | pa5
        
    Frequency knob
    components | pin | peripheral
        cs | d10 | pb6
        reset | d12 | pa6
        a0 | d9 | pc7
        sda | d11  | pa7
        sck | d13 | pa5

    Duty Cycle knob
    Components | pin | peripheral
        s1     | CN10.12 | pa12
        s2     | CN10.14 | pa11
        key    | CN10.21 | pa9

    PWM Led
    Components | pin | peripheral
        led    | d3  | pa10
*/

#include "common_includes/common_includes.h"
#include "devices/knobs.h"
#include "devices/display_driver.h"
#include "devices/st7735s.h"
#include "spi_driver/spi_driver.h"
#include "system_time/timx_utils.h"
#include "printf/printf.h"
#include "fonts/minecraftia.h"
#include "dma_driver/dma_driver.h"
#include "uart_driver/lpuart_driver.h"

int main(){
    //initialize the mcu stuff
    //initialize the gpio pins
    //setup the spi
    //run the display init commands
    //draw some background for now
    //define the knobs
    
    /*
        main loop:
            -get the knob inputs
            -create the pwm signal
            -send the values through uart
    */
}