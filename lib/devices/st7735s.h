/*
    Author: Henry Centeno
    Description:
        I found a repo by afiskon for the st7735 to use the stm32 hal. Seeing that
        my entire embedded projects is bare metal, I am reconfiguring much of the code to
        be more bare metal friendly. I will copy the code for defining the commands for
        the st7735, and define the global frame buffer. The command definitions were
        written by Claude, but separately verified from the data sheet

    Sources:
        *https://github.com/afiskon/stm32-st7735/blob/master/st7735/st7735.h
        *ST7735S datasheet v1.1 (Sitronix)
*/

#ifndef ST7735S_H
#define ST7735S_H

#include "common_includes/common_includes.h"

// Commands copied from afiskon, then edited to match my style.
// Each command byte is sent with DC low. Parameter bytes follow with DC high.

// ---- System ----
#define ST7735_NOP (0x00u) //does nothing
#define ST7735_SWRESET (0x01u) //software reset, wait 120-150 ms

// ---- Read (display info) ----
//reads 3 bytes of the display id (manufacture, driver version, driver id)
#define ST7735_RDDID (0x04u)
#define ST7735_RDDST (0x09u) //reads 4 bytes of the display status
#define ST7735_RDDPM (0x0Au) //reads 1 byte of the power mode
#define ST7735_RDDMADCTL (0x0Bu) //reads 1 byte of the current MADCTL value
#define ST7735_RDDCOLMOD (0x0Cu) //reads 1 byte of the current pixel format (COLMOD)
#define ST7735_RDDIM (0x0Du) //reads 1 byte of the image mode
#define ST7735_RDDSM (0x0Eu) //reads 1 byte of the signal mode

#define ST7735_RDDID_NBYTES (3u)
#define ST7735_RDDST_NBYTES (4u)
#define ST7735_RDDPM_NBYTES (1u)
#define ST7735_RDDMADCTL_NBYTES (1u)
#define ST7735_RDDCOLMOD_NBYTES (1u)
#define ST7735_RDDIM_NBYTES (1u)
#define ST7735_RDDSM_NBYTES (1u)

// ---- Power / display mode ----
//enter sleep mode (low power)
#define ST7735_SLPIN (0x10u)
#define ST7735_SLPOUT (0x11u) //exit sleep mode, wait 120 ms
#define ST7735_PTLON (0x12u) //partial display mode on (area set by PTLAR)
#define ST7735_NORON (0x13u) //normal display mode on (partial mode off)
#define ST7735_INVOFF (0x20u) //display inversion off
#define ST7735_INVON (0x21u) //display inversion on, some panels need this for correct colors
#define ST7735_GAMSET (0x26u) //1 param: gamma curve select (0x01=GC0, 0x02=GC1, 0x04=GC2, 0x08=GC3), default 0x01
#define ST7735_DISPOFF (0x28u) //display output off, RAM contents are kept
#define ST7735_DISPON (0x29u) //display output on

#define ST7735_GAMSET_ARGC (1u)

// ---- Window and memory access ----
//4 params: XS high, XS low, XE high, XE low (column range)
#define ST7735_CASET (0x2Au)
#define ST7735_RASET (0x2Bu) //4 params: YS high, YS low, YE high, YE low (row range)
#define ST7735_RAMWR (0x2Cu) //start writing pixels to display RAM, pixel data follows (16-bit: 2 bytes per pixel, high byte first)
#define ST7735_RAMRD (0x2Eu) //read pixels back from display RAM (dummy byte first)

#define ST7735_CASET_ARGC (4u)
#define ST7735_RASET_ARGC (4u)

// ---- Partial mode / scrolling ----
//4 params: PSL high, PSL low, PEL high, PEL low (partial area start/end row)
#define ST7735_PTLAR (0x30u)
#define ST7735_SCRLAR (0x33u) //6 params: TFA (2 bytes), VSA (2 bytes), BFA (2 bytes) (top fixed, scroll, bottom fixed area)
#define ST7735_TEOFF (0x34u) //tearing effect output off
#define ST7735_TEON (0x35u) //1 param: bit 0 = 0 V-blanking only, 1 V and H blanking (tearing effect output on)
#define ST7735_MADCTL (0x36u) //1 param: bit7 MY, 6 MX, 5 MV, 4 ML, 3 RGB (0=RGB, 1=BGR), 2 MH. mirroring, rotation, color order
#define ST7735_VSCSAD (0x37u) //2 params: 0x00, then scroll start line (0x00-0xA1)
#define ST7735_IDMOFF (0x38u) //idle mode off
#define ST7735_IDMON (0x39u) //idle mode on (8 colors, low power)
#define ST7735_COLMOD (0x3Au) //1 param: 0x03 = 12-bit, 0x05 = 16-bit (RGB565), 0x06 = 18-bit. default is 18-bit

#define ST7735_PTLAR_ARGC (4u)
#define ST7735_SCRLAR_ARGC (6u)
#define ST7735_TEON_ARGC (1u)
#define ST7735_MADCTL_ARGC (1u)
#define ST7735_VSCSAD_ARGC (2u)
#define ST7735_COLMOD_ARGC (1u)

// ---- Frame rate and inversion ----
//3 params: RTNA, FPA, BPA (line period, front porch, back porch), normal mode
#define ST7735_FRMCTR1 (0xB1u)
#define ST7735_FRMCTR2 (0xB2u) //3 params: RTNB, FPB, BPB, idle mode
#define ST7735_FRMCTR3 (0xB3u) //6 params: RTNC, FPC, BPC, RTND, FPD, BPD, partial mode
#define ST7735_INVCTR (0xB4u) //1 param: bit2 NLA, bit1 NLB, bit0 NLC (inversion type for normal, idle, partial)
#define ST7735_DISSET5 (0xB6u) //2 params, display function control. in afiskon's code, but NOT in the ST7735S datasheet (ST7735R only)

#define ST7735_FRMCTR1_ARGC (3u)
#define ST7735_FRMCTR2_ARGC (3u)
#define ST7735_FRMCTR3_ARGC (6u)
#define ST7735_INVCTR_ARGC (1u)
#define ST7735_DISSET5_ARGC (2u)

// ---- Power control (values are panel-specific, use your module's init code) ----
//3 params: AVDD+VRHP, VRHN, MODE (analog supply and gate/grayscale reference voltages)
#define ST7735_PWCTR1 (0xC0u)
#define ST7735_PWCTR2 (0xC1u) //1 param: VGH25, VGLSEL, VGHBT (gate high/low voltages)
#define ST7735_PWCTR3 (0xC2u) //2 params: APA, SAPA, DCA (op-amp current and booster cycle), normal mode
#define ST7735_PWCTR4 (0xC3u) //2 params: same layout as PWCTR3, idle mode
#define ST7735_PWCTR5 (0xC4u) //2 params: same layout as PWCTR3, partial mode
#define ST7735_VMCTR1 (0xC5u) //1 param: VCOMS[5:0] (VCOM voltage, affects contrast/flicker)
#define ST7735_VMOFCTR (0xC7u) //1 param: VMF[4:0] (VCOM offset), needs the NVM enable bit set first, rarely used

#define ST7735_PWCTR1_ARGC (3u)
#define ST7735_PWCTR2_ARGC (1u)
#define ST7735_PWCTR3_ARGC (2u)
#define ST7735_PWCTR4_ARGC (2u)
#define ST7735_PWCTR5_ARGC (2u)
#define ST7735_VMCTR1_ARGC (1u)
#define ST7735_VMOFCTR_ARGC (1u)

// ---- Read (ids) ----
//reads 1 byte, id byte 1
#define ST7735_RDID1 (0xDAu)
#define ST7735_RDID2 (0xDBu) //reads 1 byte, id byte 2
#define ST7735_RDID3 (0xDCu) //reads 1 byte, id byte 3
#define ST7735_RDID4 (0xDDu) //reads 1 byte, id byte 4 (ST7735R only, not in the ST7735S datasheet)

#define ST7735_RDID1_NBYTES (1u)
#define ST7735_RDID2_NBYTES (1u)
#define ST7735_RDID3_NBYTES (1u)
#define ST7735_RDID4_NBYTES (1u)

// ---- Gamma ----
//16 params: positive gamma curve (VRF0P, VOS0P, PK0P-PK9P, SELV0P, SELV1P, SELV62P, SELV63P), panel-specific
#define ST7735_GMCTRP1 (0xE0u)
#define ST7735_GMCTRN1 (0xE1u) //16 params: negative gamma curve, same layout as GMCTRP1, panel-specific

#define ST7735_GMCTRP1_ARGC (16u)
#define ST7735_GMCTRN1_ARGC (16u)

// ---- Gate pump ----
//1 param: bits 7-6 enable (00 off, 11 on), bits 5-4 clock level, default 0x80 (ST7735S)
#define ST7735_GCV (0xFCu)
#define ST7735_PWCTR6 (0xFCu) //same command byte as GCV. on the ST7735R it takes 2 params (power control for partial/idle mode)

#define ST7735_GCV_ARGC (1u)

// Color definitions
#define ST7735_BLACK (0x0000u)
#define ST7735_BLUE (0x001Fu)
#define ST7735_RED (0xF800u)
#define ST7735_GREEN (0x07E0u)
#define ST7735_CYAN (0x07FFu)
#define ST7735_MAGENTA (0xF81Fu)
#define ST7735_YELLOW (0xFFE0u)
#define ST7735_WHITE (0xFFFFu)
#define ST7735_COLOR565(r, g, b) ((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | (((b) & 0xF8) >> 3))

#define ST7735_HEIGHT (160u)
#define ST7735_WIDTH (128u)
#define ST7735_DIM (ST7735_HEIGHT * ST7735_WIDTH)
extern uint16_t st7735_FB[ST7735_DIM]; //the full frame buffer of continous bytes, the user can the divide this memory space as needed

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
extern const uint8_t st7735_init_cmds[];
#define ST7735_INIT_CMDS_LEN (150u)

//the transistions go as how the enum is defined below then wraps around
typedef enum st7735_cmd_state_t : uint8_t{
    READING_CMD, //goes to argc
    READING_ARGC, //goes to argv if argc != 0, else go to delay1
    READING_ARGV, //goes to delay 1
    READING_DELAY1, //goes delay2
    READING_DELAY2 //revery back to cmd
} ST7735_CMD_STATE;

extern uint8_t st7735_raset_args[ST7735_RASET_ARGC];
extern uint8_t st7735_caset_args[ST7735_CASET_ARGC];
int st7735_set_raset(uint16_t ys, uint16_t ye); //sets the raset arg to be sent through spi
int st7735_set_caset(uint16_t xs, uint16_t xe); //sets the raset arg to be sent through spi

#endif