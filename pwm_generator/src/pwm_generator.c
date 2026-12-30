/*
    Author: Henry Centeno
    Description:
        The purpose of this project is to see how the frequency and duty cycle affect the
        pwm signal. The inspiration of this project came from pwm_test where Iw as playing around
        with the values, so this project will let me play with those values with ky 040 ec11 rotary
        encodes. The values of the signal will be displayed on a tft 160 x 128 display in 16bit color
        through SPI. 

    Version 0.3:
        This version is going to lend rendering the display to the DMA SPI transfer.
        What is going to happen is that the user can twist the knobs and it will set the pwm signal as before,
        but drawing the display will only be updated if the display is not busy

    Display:
    Components | pin | peripheral
        cs | d10 | pb6
        reset | d12 | pa6
        a0 | d9 | pc7
        sda | d11  | pa7
        sck | d13 | pa5
        
    Frequency knob
    components | pin | peripheral
        s1     | CN10.1 | pc9
        s2     | CN10.2 | pc8
        key    | CN10.4 | pc6

    Duty Cycle knob
    Components | pin | peripheral
        s1     | CN7.2 | pc11
        s2     | CN7.1 | pc10
        key    | CN7.3 | pc12

    PWM Led
    Components | pin | peripheral
        led    | d2  | pa10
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

#define RUN_GBL_ERR_LED_HIGH (GPIOA->BSRR = GPIO_BSRR_BS8)
#define RUN_GBL_ERR_LED_low (GPIOA->BSRR = GPIO_BSRR_BR8)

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

volatile bool gbl_SPI_DMA_busy = false;

//initiates the pins for the display and the pwm signal
void init_gpioPins(void){
    //activate the peripherals
    RCC->AHB2ENR |= (RCC_AHB2ENR_GPIOAEN | RCC_AHB2ENR_GPIOBEN | RCC_AHB2ENR_GPIOCEN);

    //configure the moder pins
    GPIOA->MODER &= ~(
        GPIO_MODER_MODE6 | GPIO_MODER_MODE7 | GPIO_MODER_MODE5 | 
        GPIO_MODER_MODE8 | GPIO_MODER_MODE10
    );
    GPIOB->MODER &= ~(GPIO_MODER_MODE6);
    GPIOC->MODER &= ~(
        GPIO_MODER_MODE7 | GPIO_MODER_MODE9 | GPIO_MODER_MODE8 | 
        GPIO_MODER_MODE6 | GPIO_MODER_MODE10 | GPIO_MODER_MODE11 | 
        GPIO_MODER_MODE12
    );

    //cs will be idle high. CS low enables the display's chip
    GPIOB->PUPDR &= ~GPIO_PUPDR_PUPD6;
    GPIOB->PUPDR |= GPIO_PUPDR_PUPD6_0; //set cs to pull up for logic low
    RUN_CS_HIGH; //set the cs to high

    //per the st7735s reference manual, reset is is active low
    GPIOA->PUPDR &= ~GPIO_PUPDR_PUPD6;
    GPIOA->PUPDR |= GPIO_PUPDR_PUPD6_1; //set RESET to pull down for logic high
    RUN_RESET_HIGH; //set the reset to high so the display doesn't reset

    //going to default A0 to being active high as low indicates a command to be sent through spi
    // GPIOC->PUPDR &= ~GPIO_PUPDR_PUPD7;
    // GPIOC->PUPDR |= GPIO_PUPDR_PUPD7_0; //set A0 to pull up for active high
    
    //eack knob's key, s1, s2 are pull ups
    GPIOC->PUPDR &= ~(
        GPIO_PUPDR_PUPD9 | GPIO_PUPDR_PUPD8 | GPIO_PUPDR_PUPD6 |
        GPIO_PUPDR_PUPD10 | GPIO_PUPDR_PUPD11 | GPIO_PUPDR_PUPD12 | 
        GPIO_PUPDR_PUPD7
    );
    GPIOC->PUPDR |= (
        GPIO_PUPDR_PUPD9_0 | GPIO_PUPDR_PUPD8_0 | GPIO_PUPDR_PUPD6_0 |
        GPIO_PUPDR_PUPD10_0 | GPIO_PUPDR_PUPD11_0 | GPIO_PUPDR_PUPD12_0 |
        GPIO_PUPDR_PUPD7_0
    );
    RUN_AO_HIGH;

    RUN_GBL_ERR_LED_low;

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

    //set up the af and moder for pa10 as tim2 channel 4
    GPIOA->AFR[1] &= ~(GPIO_AFRH_AFSEL10);
    GPIOA->AFR[1] |= (SET_PIN(10, GPIO_AFRH_AFSEL10_Pos)); //tim2 channel 4

    //write pa5, pa7 as AF for the sda and sck for the spi
    GPIOA->MODER |= (GPIO_MODER_MODE7_1 | GPIO_MODER_MODE5_1 | GPIO_MODER_MODER10_1);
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
                    RUN_GBL_ERR_LED_HIGH;
                }else{
                    RUN_GBL_ERR_LED_low;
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
                    RUN_GBL_ERR_LED_HIGH;
                }else{
                    RUN_GBL_ERR_LED_low;
                }

                if((--argc) == 0){
                    currState = READING_DELAY1;
                }
                
                continue;
            case READING_DELAY1:
                delayAmt += spi_tx_buf; //this will hold the lower bytes of the delay
                currState = READING_DELAY2;
                
                continue;
            case READING_DELAY2:
                delayAmt |= (uint32_t)SET_PIN(spi_tx_buf, 8u); //holds the higher bytes
                delay_ms(TIM6, delayAmt); //delay the amount read
                delayAmt = 0; //reset the delay amount after the delay
                currState = READING_CMD;
                
                continue;
            default:
                continue;
        }
    }
}


//this function will get the state of the knob and store the previous state of the s1 pin
void update_km_state(KnobMachine *km, const uint32_t idr){
    KnobStates currState = km->q; //get the 
    switch (currState){
        case idle:
            currState = transitionFrom_idle(km, idr);
            break;
        case invalid:
            currState = transitionFrom_invalid(km, idr);
            break;
        case pressed:
            currState = transitionFrom_pressed(km, idr);
            break;
        case cw:
            currState = transitionFrom_cw(km, idr);
            break;
        case ccw:
            currState = transitionFrom_ccw(km, idr);
            break;
        default:
            break;
    }

    km->q = currState;
    km->prevS1 = KNOB_S1(idr, km->pinMasks) != 0;
}

/**On idle or invalid, skip handling input.
 * On pressed, the step is incremented then decrement in an oscilating pattern
 * On cw, increment the field by its step
 * On ccw, decrement the field by its step
 */
void update_frequency(const KnobStates q, float *step, float *freq){
    float newFreq = *freq; //avoid directly updating the parameter
    float newStep = *step;
    switch(q){
        case idle:
        case invalid:
            break;
        case pressed:
            newStep += FREQ_STEP;
            *step = CLAMP(MIN_FREQ_STEP, newStep, MAX_FREQ_STEP);
            
            //reverse the direction when either extreme is met
            if((*step <= MIN_FREQ_STEP) || (*step >= MAX_FREQ_STEP)){
                *step *= -1;
            }

            break;
        case cw:
            newFreq += *step;
            *freq = CLAMP(MIN_FREQ, newFreq, MAX_FREQ);
            break;
        case ccw:
            newFreq -= *step;
            *freq = CLAMP(MIN_FREQ, newFreq, MAX_FREQ);
            break;
        default:
            break;
    }
}

void update_dutyCycle(const KnobStates q, float *step, float *dc){
    float newDc = *dc;
    float newStep = *step;

    switch(q){
        case idle:
        case invalid:
            break;
        case pressed:
            newStep += DC_STEP;
            if((newStep <= MIN_DC_STEP) || (newStep >= MAX_DC_STEP)){
                newStep *= -1;
            }

            *step = newStep;
            break;
        case cw:
            newDc += *step;
            *dc = CLAMP(MIN_DC_PERCENT, newDc, MAX_DC_PERCENT);
            break;
        case ccw:
            newDc -= *step;
            *dc = CLAMP(MIN_DC_PERCENT, newDc, MAX_DC_PERCENT);
            break;
        default:
            break;
    }
}

void update_DisplayInfo(float freq, float dutyCycle, float freqStep, float dcStep){
    char buffer[250] = {0};
    Fixed freq_fixed = {0};
    Fixed dc_fixed = {0};
    Fixed freqStep_fixed = {0};
    Fixed dcStep_fixed = {0};

    //convert the frequency and duty cycle to be fixed
    float_to_fixed(freq, &freq_fixed);
    float_to_fixed(dutyCycle, &dc_fixed);
    float_to_fixed(freqStep, &freqStep_fixed);
    float_to_fixed(dcStep, &dcStep_fixed);
    freq_fixed.fraction = freq_fixed.fraction / 1000; //2 point precision
    dc_fixed.fraction = dc_fixed.fraction / 1000;
    freqStep_fixed.fraction = freqStep_fixed.fraction / 1000; //2 point precision
    dcStep_fixed.fraction = dcStep_fixed.fraction / 1000;
    
    //print the main information
    uint32_t bufSize = (uint32_t)snprintf_(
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
        TIM2->ARR, TIM2->CCR4
    );
    draw_text(3, 110, buffer, bufSize);
}

//the dma interrupt handler
void DMA1_Channel1_IRQHandler(){
    //this should fire on the TCIE flag
    if((DMA1->ISR & DMA_ISR_TCIF1) == 0){
        return; //early return in case the function was called for some other reason
    }

    //on the transfer complete, let the mcu it is safe to disable the spi-dma transfer
    gbl_SPI_DMA_busy = false;
    DMA1_Channel1->CCR &= ~DMA_CCR_EN;
    spi_dma_close_transmit(SPI1, DMA1_Channel1);

    //clear the tcie flag
    DMA1->IFCR = DMA_IFCR_CTCIF1;
}

int main(void){
    //initialize the mcu stuff
    //use the 24 Mhz HSE as the system clock
    activate_SWS_RCC_HSE();

    //initialize the gpio pins
    init_gpioPins();

    //using tim6 once again as the basic timer
    RCC->APB1ENR1 |= (RCC_APB1ENR1_TIM6EN | RCC_APB1ENR1_TIM2EN);
    init_tim(TIM6);
    init_tim(TIM2);

    //set up the spi
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
    init_spi(SPI1, CPOL_L_CPHA_L, SPI_BR_2, false, simplex_txonly);
    set_spi_dataSize(SPI1, false); //use the 8bits for the commands initially
    enable_spi(SPI1);

    //configure tim2_ch4 as pwm
    uint32_t pwm_mask = (TIM_CCMR2_OC4PE | SET_PIN(0b110, TIM_CCMR2_OC4M_Pos));
    uint32_t ccer_mask = TIM_CCER_CC4E;
    cfgr_tim_ccmr2(TIM2, pwm_mask, ccer_mask);
    tim_setup_pwm(TIM2, INITIAL_FREQ); //1000 hz frequency
    TIM2->CCR4 = update_pwm_dutyCycle(TIM2, INITIAL_DC); //target a duty cycle of 50%
    
    //run the display init commands
    RUN_CS_LOW;
    init_st7735s();
    delay_ms(TIM6, 500);

    //send ramwr command to start a continuous stream of data for the display
    RUN_AO_LOW;
    uint8_t cmd = ST7735_RAMWR;
    spi_transmit_8bit(SPI1, &cmd, sizeof(cmd));
    RUN_AO_HIGH;

    //set up the dma that will transfer for the spi
    RCC->AHB1ENR |= (RCC_AHB1ENR_DMA1EN | RCC_AHB1ENR_DMAMUX1EN);
    DMAMUX1_Channel0->CCR &= ~DMAMUX_CxCR_DMAREQ_ID;
    DMAMUX1_Channel0->CCR |= SET_PIN(11, DMAMUX_CxCR_DMAREQ_ID_Pos);
    init_dma(DMA1_Channel1, true, true, false);

    dma_set_m2p(
        DMA1_Channel1, dma_halfWord, dma_halfWord, dma_high, 
        &st7735_FB, &SPI1->DR, ST7735_DIM
    );

    //set up the dma interrupt
    NVIC_SetPriority(DMA1_Channel1_IRQn, 1);
    NVIC_EnableIRQ(DMA1_Channel1_IRQn);

    //define the knobs
    KnobMachine freqKnob = {0};
    KnobMachine dcKnob = {0};

    //recall that each pin lives on GPIOC
    freqKnob.pinMasks |= (
        SET_PIN(9, S1_POS) |
        SET_PIN(8, S2_POS) |
        SET_PIN(6, KEY_POS) 
    );

    dcKnob.pinMasks |= (
        SET_PIN(11, S1_POS) |
        SET_PIN(10, S2_POS) |
        SET_PIN(12, KEY_POS) 
    );

    float freqStep = FREQ_STEP;
    float dcStep = DC_STEP;
    float freq = (float)INITIAL_FREQ;
    float dutyCycle = INITIAL_DC;

    //draw some background for now
    set_spi_dataSize(SPI1, true); //sending 16 bit colors
    enable_spi(SPI1);

    set_display_window(ST7735_HEIGHT, ST7735_WIDTH, st7735_FB, ST7735_DIM);
    set_display_background(COLOR_16BIT(117, 132, 135));
    // set_display_background(ST7735_BLUE);
    fill_display_background(0, ST7735_DIM);
    char buffer[255] = {0};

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

    update_DisplayInfo(freq, dutyCycle, freqStep, dcStep);

    //write to the display
    gbl_SPI_DMA_busy = true;
    dma_transfer_activate(DMA1_Channel1, false, false, true);
    spi_dma_start_transmit(SPI1, DMA1_Channel1);

    while(1){
        const uint32_t c_idr = ~GPIOC->IDR; //flipping the bits as 0 is logic high beacuse of the PU resistors

        //get the state of each knob
        update_km_state(&freqKnob, c_idr);
        update_km_state(&dcKnob, c_idr);

        //continue if state is idle or invalid
        if(
            ((freqKnob.q == idle) || (freqKnob.q == invalid)) &&
            ((dcKnob.q == idle) || (dcKnob.q == invalid))
        ){
            continue;
        }

        update_frequency(freqKnob.q, &freqStep, &freq);
        update_dutyCycle(dcKnob.q, &dcStep, &dutyCycle);

        TIM2->ARR = setTimARR((uint32_t)freq); //uodate frequency will ensure the freq is not 0
        TIM2->CCR4 = update_pwm_dutyCycle(TIM2, dutyCycle);
        TIM2->CR1 |= TIM_CR1_ARPE;

        if(!gbl_SPI_DMA_busy){
            gbl_SPI_DMA_busy = true;
            update_DisplayInfo(freq, dutyCycle, freqStep, dcStep);
            // spi_transmit_16bit(SPI1, st7735_FB, ST7735_DIM);

            //reactivate the spi dma transfer
            enable_spi(SPI1);
            dma_transfer_activate(DMA1_Channel1, false, false, true);
            spi_dma_start_transmit(SPI1, DMA1_Channel1);
        }
    }

    return 0;
}