/*
    Author: Henry Centeno
    Description:
        This is to test the msp1803 st7735s 128 x 160 display

    components | pin | peripheral
        cs | d10 | pb6
        reset | d12 | pa6
        a0 | d9 | pc7
        sda | d11  | pa7
        sck | d13 | pa5
*/

#include "common_includes/common_includes.h"
#include "spi_driver/spi_driver.h"
// #include "dma_driver/dma_driver.h"
#include "stm32g474xx.h"
#include "system_time/timx_utils.h"
#include "devices/st7735s.h"

#define CS_SET (GPIO_BSRR_BS6)
#define CS_RESET (GPIO_BRR_BR6)
#define RUN_CS_HIGH (GPIOB->BSRR = CS_SET)
#define RUN_CS_LOW (GPIOB->BSRR = CS_RESET)

#define RESET_SET (GPIO_BSRR_BS6)
#define RESET_RESET (GPIO_BRR_BR6)
#define RUN_RESET_HIGH (GPIOA->BSRR = RESET_SET)
#define RUN_RESET_LOW (GPIOA->BSRR = RESET_RESET)

#define A0_SET (GPIO_BSRR_BS7)
#define A0_RESET (GPIO_BRR_BR7)
#define RUN_AO_HIGH (GPIOC->BSRR = A0_SET)
#define RUN_AO_LOW (GPIOC->BSRR = A0_RESET)


//initiates the pins for the display
void init_gpioPins(void){
    //activate the peripherals
    RCC->AHB2ENR |= (RCC_AHB2ENR_GPIOAEN | RCC_AHB2ENR_GPIOBEN | RCC_AHB2ENR_GPIOCEN);

    //configure the moder pins
    GPIOA->MODER &= ~(GPIO_MODER_MODE6 | GPIO_MODER_MODE7 | GPIO_MODER_MODE5);
    GPIOB->MODER &= ~(GPIO_MODER_MODE6);
    GPIOC->MODER &= ~(GPIO_MODER_MODE7);

    //cs will be idle high. CS low enables the display's chip
    GPIOB->PUPDR &= ~GPIO_PUPDR_PUPD6;
    GPIOB->PUPDR |= GPIO_PUPDR_PUPD6_0; //set cs to pull up for logic low
    RUN_CS_HIGH; //set the cs to high

    //per the st7735s reference manual, reset is is active low
    GPIOA->PUPDR &= ~GPIO_PUPDR_PUPD6;
    GPIOA->PUPDR |= GPIO_PUPDR_PUPD6_1; //set RESET to pull down for logic high
    RUN_RESET_LOW; //set the reset to low
    
    //CS, Reset, and A0 set up as general output
    GPIOA->MODER |= (GPIO_MODER_MODE6_0); //reset
    GPIOB->MODER |= (GPIO_MODER_MODE6_0); //cs
    GPIOC->MODER |= (GPIO_MODER_MODE7_0); //ao

    //configure sda and sck pin
    //configure the af pins
    GPIOA->AFR[0] &= ~(GPIO_AFRL_AFSEL5 | GPIO_AFRL_AFSEL7); //af5 for SPI 1
    GPIOA->AFR[0] |= (SET_PIN(5, GPIO_AFRL_AFSEL5_Pos) | SET_PIN(5, GPIO_AFRL_AFSEL7_Pos));

    //per the datasheet, set the speed to ob11
    GPIOA->OSPEEDR &= ~(GPIO_OSPEEDR_OSPEED5 | GPIO_OSPEEDR_OSPEED7);
    GPIOA->OSPEEDR |= (GPIO_OSPEEDR_OSPEED5 | GPIO_OSPEEDR_OSPEED7); //very high speed

    /*
        The user manual of the msp1803 has the sda bit sampled on a clock rising edge,
        so I plan to set the pins to pull down to maintain a low idle state for both
        the sda and sck lines
    */
    //set pa5, pa7 to pull down
    GPIOA->PUPDR &= ~(GPIO_PUPDR_PUPD5 | GPIO_PUPDR_PUPD7);
    GPIOA->PUPDR |= (GPIO_PUPDR_PUPD5_1 | GPIO_PUPDR_PUPD7_1);
    //write pa5, pa7 as AF for the sda and sck for the spi
    GPIOA->MODER |= (GPIO_MODER_MODE7_1 | GPIO_MODER_MODE5_1);
}

/*
    The steps to read the table are as such:
        1. read the command and send it with a0 low through the spi
        2. the next entry is assumed to be N args
            *if n is 0, the next two bytes are assumed to be the delay. 
            *if n is not 0, the next n bytes are the arguments
        3. if sending the arguments, A0 must first be driven high
        4. after all that, the next 2 bytes is assumed to be the delay
    This is repeated for the whole table.
*/
void init_st7735s(void){
    uint16_t delayAmt = 0;
    ST7735_CMD_STATE currState = READING_CMD;
    uint8_t argc = 0;

    for(uint16_t i = 0; i < ST7735_INIT_CMDS_LEN; i++){
        switch(currState){
            case READING_CMD: //set the a0 low
                break;
            case READING_ARGC:
                break;
            case READING_ARGV:
                break;
            case READING_DELAY1:
                break;
            case READING_DELAY2:
                break;
            default:
                continue;
        }
    }
}

int main(void){
    //initializations
    //set up 24 Mhz hse as the system clock
    activate_SWS_RCC_HSE();

    //use the tim6 as a basic timer
    RCC->APB1ENR1 |= RCC_APB1ENR1_TIM6EN;
    init_tim(TIM6);

    init_gpioPins();

    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
    //following the spi configuration laid out in the user manual for the msp1803
    init_spi(SPI1, CPOL_L_CPHA_L, SPI_BR_2, false, simplex_txonly);
    set_spi_dataSize(SPI1, false); //first set up the spi to send 8 bits
    enable_spi(SPI1);

    //run the init cmds for the st7735s
    RUN_CS_LOW; //enable the device chip
    init_st7735s();

}