/*
    Author: Henry Centeno
    Description:
        This function is to test how the display driver will draw shapes

    components | pin | peripheral
        cs | d10 | pb6
        reset | d12 | pa6
        a0 | d9 | pc7
        sda | d11  | pa7
        sck | d13 | pa5
        led | d7 | pa8
*/

#include "common_includes/common_includes.h"
#include "devices/display_driver.h"
#include "spi_driver/spi_driver.h"
#include "dma_driver/dma_driver.h"
#include "uart_driver/lpuart_driver.h"
#include "stm32g474xx.h"
#include "system_time/timx_utils.h"
#include "devices/st7735s.h"

#define CS_SET (GPIO_BSRR_BS6)
#define CS_RESET (GPIO_BSRR_BR6)
#define RUN_CS_HIGH (GPIOB->BSRR = CS_SET)
#define RUN_CS_LOW (GPIOB->BSRR = CS_RESET)

#define RESET_SET (GPIO_BSRR_BS6)
#define RESET_RESET (GPIO_BSRR_BR6)
#define RUN_RESET_HIGH (GPIOA->BSRR = RESET_SET)
#define RUN_RESET_LOW (GPIOA->BSRR = RESET_RESET)

#define A0_SET (GPIO_BSRR_BS7)
#define A0_RESET (GPIO_BSRR_BR7)
#define RUN_AO_HIGH (GPIOC->BSRR = A0_SET)
#define RUN_AO_LOW (GPIOC->BSRR = A0_RESET)

#define RUN_SPI_ERR_LED_HIGH (GPIOA->BSRR = GPIO_BSRR_BS8)
#define RUN_SPI_ERR_LED_low (GPIOA->BSRR = GPIO_BSRR_BR8)

volatile bool GBL_DISABLE_SPI_DMA = false; //this just lets the mcu know if it is safe to stop the dma transfer

//initiates the pins for the display
void init_gpioPins(void){
    //activate the peripherals
    RCC->AHB2ENR |= (RCC_AHB2ENR_GPIOAEN | RCC_AHB2ENR_GPIOBEN | RCC_AHB2ENR_GPIOCEN);

    //configure the moder pins
    GPIOA->MODER &= ~(GPIO_MODER_MODE6 | GPIO_MODER_MODE7 | GPIO_MODER_MODE5 | GPIO_MODER_MODE8);
    GPIOB->MODER &= ~(GPIO_MODER_MODE6);
    GPIOC->MODER &= ~(GPIO_MODER_MODE7);

    //cs will be idle high. CS low enables the display's chip
    GPIOB->PUPDR &= ~GPIO_PUPDR_PUPD6;
    GPIOB->PUPDR |= GPIO_PUPDR_PUPD6_0; //set cs to pull up for logic low
    RUN_CS_HIGH; //set the cs to high

    //per the st7735s reference manual, reset is is active low
    GPIOA->PUPDR &= ~GPIO_PUPDR_PUPD6;
    GPIOA->PUPDR |= GPIO_PUPDR_PUPD6_1; //set RESET to pull down for logic high
    RUN_RESET_HIGH; //set the reset to high so the display doesn't reset

    //going to default A0 to being active high as low indicates a command to be sent through spi
    GPIOC->PUPDR &= ~GPIO_PUPDR_PUPD7;
    GPIOC->PUPDR |= GPIO_PUPDR_PUPD7_0; //set A0 to pull up for active high
    RUN_AO_HIGH;

    RUN_SPI_ERR_LED_low;

    //CS, Reset, and A0 set up as general output
    GPIOA->MODER |= (GPIO_MODER_MODE6_0 | GPIO_MODER_MODE8_0); //reset and the err led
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
    uint32_t delayAmt = 0;
    ST7735_CMD_STATE currState = READING_CMD;
    uint8_t argc = 0;

    for(uint16_t i = 0; i < ST7735_INIT_CMDS_LEN; i++){
        const uint8_t spi_tx_buf = st7735_init_cmds[i]; //the thing that spi will transmit
        switch(currState){
            case READING_CMD: //set the a0 low
                RUN_AO_LOW; //sending a command
                if(spi_transmit_8bit(SPI1, &spi_tx_buf, sizeof(spi_tx_buf)) == 1){
                    RUN_SPI_ERR_LED_HIGH;
                }else{
                    RUN_SPI_ERR_LED_low;
                }

                // client_transmit(&spi_tx_buf, sizeof(spi_tx_buf));
                currState = READING_ARGC; //the argc is next
                RUN_AO_HIGH; //going to send data from now on
                
                continue;
            case READING_ARGC:
                argc = spi_tx_buf; //at this point, the tx buf holds argc
                currState = (argc != 0) ? READING_ARGV : READING_DELAY1;
                
                continue;
            case READING_ARGV:
                //reading the arguments
                // client_transmit(&spi_tx_buf, sizeof(spi_tx_buf));
                // spi_transmit_8bit(SPI1, &spi_tx_buf, sizeof(spi_tx_buf));
                if(spi_transmit_8bit(SPI1, &spi_tx_buf, sizeof(spi_tx_buf)) == 1){
                    RUN_SPI_ERR_LED_HIGH;
                }else{
                    RUN_SPI_ERR_LED_low;
                }

                if((--argc) == 0){
                    currState = READING_DELAY1;
                }
                
                continue;
            case READING_DELAY1:
                delayAmt += spi_tx_buf;
                currState = READING_DELAY2;
                
                continue;
            case READING_DELAY2:
                delayAmt += (uint16_t)spi_tx_buf;
                delay_ms(TIM6, delayAmt); //delay the amount read
                delayAmt = 0; //reset the delay amount after the delay
                currState = READING_CMD;
                
                continue;
            default:
                continue;
        }
    }
}

//the dma interrupt handler
void DMA1_Channel1_IRQHandler(){
    //this should fire on the TCIE flag
    if((DMA1->ISR & DMA_ISR_TCIF1) == 0){
        return; //early return in case the function was called for some other reason
    }

    //on the transfer complete, let the mcu it is safe to disable the spi-dma transfer
    GBL_DISABLE_SPI_DMA = true;

    //clear the tcie flag
    DMA1->IFCR = ~DMA_IFCR_CTCIF1;
}

int main(void){
    //initializations
    //set up 24 Mhz hse as the system clock
    activate_SWS_RCC_HSE();

    //use the tim6 as a basic timer
    RCC->APB1ENR1 |= RCC_APB1ENR1_TIM6EN;
    init_tim(TIM6);

    // init_lpuart();

    init_gpioPins();

    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
    //following the spi configuration laid out in the user manual for the msp1803
    init_spi(SPI1, CPOL_L_CPHA_L, SPI_BR_2, false, simplex_txonly);
    set_spi_dataSize(SPI1, false); //first set up the spi to send 8 bits
    enable_spi(SPI1);

    //run the init cmds for the st7735s
    RUN_CS_LOW; //enable the device chip
    init_st7735s();
    
    //send a ramwr command to start continuous data stream to draw the display
    RUN_AO_LOW;
    uint8_t cmd = ST7735_RAMWR;
    spi_transmit_8bit(SPI1, &cmd, sizeof(uint8_t));
    RUN_AO_HIGH; //start sending data again

    //reconfigure the spi to be 16bit
    set_spi_dataSize(SPI1, true);
    enable_spi(SPI1);

    //configure the DMA and the dmamux
    RCC->AHB1ENR |= (RCC_AHB1ENR_DMA1EN | RCC_AHB1ENR_DMAMUX1EN);
    
    //connect the dmamux channel to spi1 tx resouce so the dma can work
    DMAMUX1_Channel0->CCR &= ~DMAMUX_CxCR_DMAREQ_ID;
    DMAMUX1_Channel0->CCR = SET_PIN(11, DMAMUX_CxCR_DMAREQ_ID_Pos); //from the table in the RM on page 420
    init_dma(DMA1_Channel1, true, true, false);

    //the dma will transfer from the frame buffer to the spi
    dma_set_m2p(
        DMA1_Channel1, dma_halfWord, dma_halfWord, dma_high,
        &st7735_FB, &SPI1->DR, ST7735_DIM
    );

    //set the display context window and its frame buffer
    set_display_window(ST7735_HEIGHT, ST7735_WIDTH, st7735_FB, ST7735_DIM); //set up the dimensions of the display

    set_display_background(ST7735_WHITE); //random color, I want to see what this would look like
    fill_display_background(0, ST7735_DIM);

    //draw a bunch a shapes to the screen
    draw_pixel(0, 0, ST7735_RED);
    draw_pixel(0, 1, ST7735_RED);
    draw_pixel(1, 0, ST7735_RED);
    draw_pixel(1, 1, ST7735_RED);

    draw_pixel(ST7735_WIDTH - 1, 0, ST7735_BLUE);
    draw_pixel(ST7735_WIDTH - 1, 1, ST7735_BLUE);
    draw_pixel(ST7735_WIDTH - 2, 0, ST7735_BLUE);
    draw_pixel(ST7735_WIDTH - 2, 1, ST7735_BLUE);

    
    draw_pixel(0, ST7735_HEIGHT - 1, ST7735_COLOR565(20, 170, 100));
    draw_pixel(0,  ST7735_HEIGHT - 2, ST7735_COLOR565(20, 170, 100));
    draw_pixel(1, ST7735_HEIGHT - 1, ST7735_COLOR565(20, 170, 100));
    draw_pixel(1,  ST7735_HEIGHT - 2, ST7735_COLOR565(20, 170, 100));

    draw_pixel(ST7735_WIDTH - 1, ST7735_HEIGHT - 1, ST7735_COLOR565(200, 57, 232));
    draw_pixel(ST7735_WIDTH - 1, ST7735_HEIGHT - 2, ST7735_COLOR565(200, 57, 232));
    draw_pixel(ST7735_WIDTH - 2, ST7735_HEIGHT - 1, ST7735_COLOR565(200, 57, 232));
    draw_pixel(ST7735_WIDTH - 2, ST7735_HEIGHT - 2, ST7735_COLOR565(200, 57, 232));

    draw_rectangle(50, 50, 50, 50, ST7735_RED);
    draw_rectangle(ST7735_WIDTH - 40, 55, 40, 40, ST7735_GREEN);
    draw_circle(50, 50, 30, ST7735_COLOR565(255, 187, 12));
    draw_circle(25, 150, 16, ST7735_COLOR565(255, 187, 12));
    draw_circle(0, 75, 8, ST7735_BLACK);
    draw_circle((ST7735_WIDTH / 2u), (ST7735_HEIGHT / 2u), 15, ST7735_BLUE);
    draw_rectangle((ST7735_WIDTH / 2u), (ST7735_HEIGHT / 2u), 6, 6, ST7735_COLOR565(255, 32, 32));
    draw_line(0, 5, 50, 5, ST7735_BLACK);
    draw_line(1, 5, 1, 20, ST7735_RED);
    draw_line(0, 0, 50, 50, ST7735_GREEN);
    draw_line(50, 0, 30, 6, ST7735_COLOR565(255, 123, 53));
    draw_line(ST7735_WIDTH -1, 0, 0, ST7735_HEIGHT - 1, ST7735_BLACK);
    draw_line(ST7735_WIDTH -1, 0, 0, ST7735_HEIGHT, ST7735_RED);
    draw_line(30, 15, 35, 50, ST7735_COLOR565(87, 200, 122));
    draw_line(35, 50, 70, 32, ST7735_COLOR565(87, 200, 122));
    draw_line(30, 15, 70, 32, ST7735_COLOR565(122, 200, 122));
    draw_circle(100, 100, 23, ST7735_COLOR565(176, 76, 91));
    draw_triangle(5, 5, 15, 3, 40,40, ST7735_RED);
    draw_triangle(62, 5, 75, 3, 40,40, ST7735_BLACK);
    draw_triangle(56, 43, 23, 76, 100, 25, ST7735_GREEN);
    draw_triangle(78, 53, 34, 53, 34, 34, ST7735_BLUE); //skipped
    draw_triangle(140, 0, 76, 50, 15, 20, ST7735_COLOR565(255, 64, 120));
    draw_triangle(25, 63, 50, 63, 90, 90, ST7735_COLOR565(127, 127, 127));
    
    dma_transfer_activate(DMA1_Channel1, false, false, true); //just interrupt on the transfer complete

    //set up the dma interrupt
    NVIC_SetPriority(DMA1_Channel1_IRQn, 1);
    NVIC_EnableIRQ(DMA1_Channel1_IRQn);

    spi_dma_start_transmit(SPI1, DMA1_Channel1);

    while(1){
        //check if it is safe to disable the spi
        if(GBL_DISABLE_SPI_DMA){
            DMA1_Channel1->CCR &= ~DMA_CCR_EN;
            spi_dma_close_transmit(SPI1, DMA1_Channel1);
        }
    }

    return 0;
}