/*
    Author: Henry Centeno
    Description:
        Provided necessary definitions for the externs
*/

#include "st7735s.h"

/*
    This table will be read a flat read of commands, its arguments and delays.
    The steps to read the table are as such:
        1. read the command and send it with a0 low through the spi
        2. the next entry is assumed to be N args
            *if n is 0, the next two bytes are assumed to be the delay. 
            *if n is not 0, the next n bytes are the arguments
        3. if sending the arguments, A0 must first be driven high
        4. after all that, the next 2 bytes is assumed to be the delay
    This is repeated for the whole table.
*/
//the table is from adafruit reconfigure for my use case
const uint8_t st7735_init_cmds[] = {
    ST7735_SWRESET, 0, 150, 0, //wait 150 ms
    ST7735_SLPOUT, 0, 120, 0, //wait 120 ms
    ST7735_FRMCTR1, 3, 0x01u, 0x2Cu, 0x2Du, 0, 0,
    ST7735_FRMCTR2, 3, 0x01u, 0x2Cu, 0x2Du, 0, 0,
    ST7735_FRMCTR3, 6, 0x01u, 0x2Cu, 0x2Du, 0x01u, 0x2Cu, 0x2Du, 0, 0,
    ST7735_INVCTR, 1, 0x07u, 0, 0,
    ST7735_PWCTR1, 3, 0xA2u, 0x02u, 0x84u, 0, 0,
    ST7735_PWCTR2, 1, 0xC5u, 0, 0,
    ST7735_PWCTR3, 2, 0x0Au, 0x00u, 0, 0,
    ST7735_PWCTR4, 2, 0x8Au, 0x2Au, 0, 0,
    ST7735_PWCTR5, 2, 0x8Au, 0xEEu, 0, 0,
    ST7735_VMCTR1, 1, 0x0Eu, 0, 0,
    ST7735_INVOFF, 0, 0, 0,
    ST7735_MADCTL, 1, 0xC0u, 0, 0,
    ST7735_COLMOD, 1, 0x05u, 0, 0,
    ST7735_RASET, 4, 0x00u, 0x00u, 0x00u, 0x9Fu, 0, 0,
    ST7735_CASET, 4, 0x00u, 0x00u, 0x00u, 0x7Fu, 0, 0,
    ST7735_GMCTRP1, 16, 0x02u, 0x1Cu, 0x07u, 0x12u, 
                        0x37u, 0x32u, 0x29u, 0x2Du, 
                        0x29u, 0x25u, 0x2Bu, 0x39u, 
                        0x00u, 0x01u, 0x03u, 0x10u, 0, 0,
    ST7735_GMCTRN1, 16, 0x03u, 0x1Du, 0x07u, 0x06u, 
                        0x2Eu, 0x2Cu, 0x29u, 0x2Du, 
                        0x2Eu, 0x2Eu, 0x37u, 0x3Fu,
                        0x00u, 0x00u, 0x02u, 0x10u, 0, 0,
    ST7735_NORON, 0, 10, 0,
    ST7735_DISPON, 0, 100, 0
};

//define the global external arrays
uint16_t st7735_FB[ST7735_HEIGHT * ST7735_WIDTH] = {0};
uint8_t st7735_raset_args[ST7735_RASET_ARGC] = {0};
uint8_t st7735_caset_args[ST7735_CASET_ARGC] = {0};

int st7735_set_raset(uint16_t ys, uint16_t ye){
    //YS [15:0] always must be equal to or less than YE [15:0]
    if(ys > ye){
        return 1;
    }

    //parameters are YS high, YS low, YE high, YE low of the bits
    st7735_raset_args[0] = (uint8_t)(ys >> 8u);
    st7735_raset_args[1] = (uint8_t)(ys << 8u);
    st7735_raset_args[2] = (uint8_t)(ye >> 8u);
    st7735_raset_args[3] = (uint8_t)(ye << 8u);

    return 0;
}

int st7735_set_caset(uint16_t xs, uint16_t xe){
    //XS [15:0] always must be equal to or less than XE [15:0]
    if(xs > xe){
        return 1;
    }

    //parameters are XS high, XS low, XE high, XE low of the bits
    st7735_caset_args[0] = (uint8_t)(xs >> 8u);
    st7735_caset_args[1] = (uint8_t)(xs << 8u);
    st7735_caset_args[2] = (uint8_t)(xe >> 8u);
    st7735_caset_args[3] = (uint8_t)(xe << 8u);

    return 0;
}
