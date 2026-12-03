/*
    Author: Henry Centeno
    Description:
        Implementation of the spi driver
*/

#include "spi_driver.h"
#include "dma_driver/dma_driver.h"

int init_spi(SPI_TypeDef *spiX, const SPI_Config spi_timing, const SPI_BR br, const bool lsb, SPI_Mode mode){
    //following the procedure of configuring the SPI per page 1838 of the reference manual
    //error check args
    if(spiX == NULL){
       return 1; 
    }
    
    //create a clean slate for the spiX registers
    spiX->CR1 = 0;
    uint32_t tmpCR1 = 0; //avoid directly setting the spi cr register on invalid arguments

    //mcu will always be master
    tmpCR1 |= (SPI_CR1_MSTR | SPI_CR1_SSI | SPI_CR1_SSM);

    //configure the serial clock baud rate
    switch(br){
        case SPI_BR_2: //BR[0:2] 000
            break;
        case SPI_BR_4: //BR[0:2] 001
            tmpCR1 |= SET_PIN(0b001, SPI_CR1_BR_Pos);
            break;
        case SPI_BR_8: //BR[0:2] 010
            tmpCR1 |= SET_PIN(0b010, SPI_CR1_BR_Pos);
            break;
        case SPI_BR_16: //BR[0:2] 011
            tmpCR1 |= SET_PIN(0b011, SPI_CR1_BR_Pos);
            break;
        case SPI_BR_32: //BR[0:2] 100
            tmpCR1 |= SET_PIN(0b100, SPI_CR1_BR_Pos);
            break;
        case SPI_BR_64: //BR[0:2] 101
            tmpCR1 |= SET_PIN(0b101, SPI_CR1_BR_Pos);
            break;
        case SPI_BR_128: //BR[0:2] 110
            tmpCR1 |= SET_PIN(0b110, SPI_CR1_BR_Pos);
            break;
        case SPI_BR_256: //BR[0:2] 111
            tmpCR1 |= SET_PIN(0b111, SPI_CR1_BR_Pos);
            break;
        default: //invalid baud rate
            return 1;
    }

    //configure the cpol and cpha bits per the spi_timing
    switch(spi_timing){
        case CPOL_L_CPHA_L:
            break;
        case CPOL_L_CPHA_H:
            tmpCR1 |= SPI_CR1_CPHA;
            break;
        case CPOL_H_CPHA_L:
            tmpCR1 |= SPI_CR1_CPOL;
            break;
        case CPOL_H_CPHA_H:
            tmpCR1 |= (SPI_CR1_CPOL | SPI_CR1_CPHA);
            break;
        default:
            return 1; //the spi config was something else
    }
    
    //configure per the mode
    switch(mode){
        case full_duplex: //full duplex is set as the defualt config
            break;
        case half_duplex:
            tmpCR1 |= (SPI_CR1_BIDIMODE);
            break;
        case simplex_rxonly:
            tmpCR1 |= (SPI_CR1_RXONLY | SPI_CR1_BIDIOE);
            break;
        case simplex_txonly:
            tmpCR1 |= (SPI_CR1_BIDIMODE | SPI_CR1_BIDIOE);
            break;
        default: //invalid mode
            return 1;
    }

    //spi is assumed to be msb
    if(lsb){
        tmpCR1 |= SPI_CR1_LSBFIRST;
    }

    //write the cr1 register as at this point the arguments are known to be invalid
    spiX->CR1 = tmpCR1;

    return 0;
}

void set_spi_dataSize(SPI_TypeDef *spiX, const bool use16Bits){
    if(spiX == NULL){
        return;
    }

    //disable the spi if its set
    if(spiX->CR1 & SPI_CR1_SPE){
        spiX->CR1 &= ~SPI_CR1_SPE; //clear that bit
    }

    //clear the ds already present for the spi
    spiX->CR2 &= ~(SPI_CR2_DS | SPI_CR2_FRXTH);

    //8-bit will be the default
    if(use16Bits){
        spiX->CR2 |= SPI_CR2_DS;
    }else{
        spiX->CR2 |= (SET_PIN(7u, SPI_CR2_DS_Pos) | SPI_CR2_FRXTH);
    }
}

int disable_spi(SPI_TypeDef *spiX){
    //following the disable procedure per the rm
    volatile uint16_t MAX_TIMEOUT = 0xFFFF;

    //in receive only
    if(spiX->CR1 & SPI_CR1_RXONLY){
        //disable the spi
        spiX->CR1 &= ~SPI_CR1_SPE;
        
        //wait until bsy = 0
        while(spiX->SR & SPI_SR_BSY){
            if((--MAX_TIMEOUT) == 0){
                return 1;
            }
        }
    }else{ //not in receive only
        //wait until ftlvl == 00
        MAX_TIMEOUT = 0xFFFF; //reset the timeout
        while(spiX->SR & SPI_SR_FTLVL){
            if((--MAX_TIMEOUT) == 0){
                return 1;
            }
        }

        //wait until bsy = 0
        MAX_TIMEOUT = 0xFFFF; //reset the timeout
        while(spiX->SR & SPI_SR_BSY){
            if((--MAX_TIMEOUT) == 0){
                return 1;
            }
        }

        //disable the spi
        spiX->CR1 &= ~SPI_CR1_SPE;

    }
    
    //read data until frlvl == 00
    while(spiX->SR & SPI_SR_FRLVL){
        if((spiX->CR2 & SPI_CR2_DS) == SPI_CR2_DS){ //check if the ds is set for 16 bit
            (void)*(volatile uint16_t *) &spiX->DR; //read the whole register
        }else{ //only other ds is 8 in my implementation
            (void)*(volatile uint8_t *) &spiX->DR;
        }
    }
    
    return 0;
}

//simplex mode transmission functions 
int spi_transmit_8bit(SPI_TypeDef *spiX, const uint8_t* data, const uint32_t dataLen){
    //following the procedure for transmission laid out in page 1839 of the RM
    //wait until the spi is not busy
    volatile uint16_t MAX_TMEOUT = 0xFFFF; //maximum cpu clock cycles to wait for the spi bus to not be busy
    while(spiX->SR & SPI_SR_BSY){
        if((--MAX_TMEOUT) == 0){
            return 1; //busy timeout
        }
    }

    //for each byte of the data, send it if its not consider full defined as 11 for the ftvlv
    for(uint32_t i = 0; i < dataLen; i++){
        MAX_TMEOUT = 0xFFFF; //reset the timeout for each data point
        //only write if the txfifo is half empty
        while((spiX->SR & SPI_SR_FTLVL) == SPI_SR_FTLVL){
            if((--MAX_TMEOUT) == 0){
                return 1; //busy timeout
            }
        }

        //since the DR is a uint32_t register, to avoid the data being zero-filled, treat the register as a uint8t
        *(volatile uint8_t *)&spiX->DR = data[i];
    }

    //wait until the txfifo is empty
    MAX_TMEOUT = 0xFFFF; //reset the timeout
    while((spiX->SR & SPI_SR_TXE) == 0){
        if((--MAX_TMEOUT) == 0){
            return 1; //txne timeout
        }
    }

    //then wait for it to not be busy
    MAX_TMEOUT = 0xFFFF; //reset the timeout
    while(spiX->SR & SPI_SR_BSY){
        if((--MAX_TMEOUT) == 0){
            return 1; //busy timeout
        }
    }

    return 0;
}

int spi_transmit_16bit(SPI_TypeDef *spiX, const uint16_t* data, const uint32_t dataLen){
volatile uint16_t MAX_TMEOUT = 0xFFFF; //maximum cpu clock cycles to wait for the spi bus to not be busy
    while(spiX->SR & SPI_SR_BSY){
        if((--MAX_TMEOUT) == 0){
            return 1; //busy timeout
        }
    }

    //for each byte of the data, send it if its not consider full defined as 11 for the ftvlv
    for(uint32_t i = 0; i < dataLen; i++){
        //only write if the txfifo is half empty
        MAX_TMEOUT = 0xFFFF; //reset the timeout for each data point
        while((spiX->SR & SPI_SR_FTLVL) == SPI_SR_FTLVL){
            if((--MAX_TMEOUT) == 0){
                return 1; //busy timeout
            }
        }

        //since the DR is a uint32_t register, to avoid the data being zero-filled, treat the register as a uint8t
        *(volatile uint16_t *)&spiX->DR = data[i];
    }

    //wait until the txfifo is empty
    MAX_TMEOUT = 0xFFFF; //reset the timeout
    while((spiX->SR & SPI_SR_TXE) == 0){
        if((--MAX_TMEOUT) == 0){
            return 1; //busy timeout
        }
    }

    //then wait for it to not be busy
    MAX_TMEOUT = 0xFFFF; //reset the timeout
    while(spiX->SR & SPI_SR_BSY){
        if((--MAX_TMEOUT) == 0){
            return 1; //busy timeout
        }
    }

    return 0;
}
// int spi_miso_8bit(SPI_TypeDef *spiX, const uint8_t* buffer, const uint32_t bufLen);
// int spi_miso_16bit(SPI_TypeDef *spiX, const uint16_t* buffer, const uint32_t bufLen);

/*
    for the dma transmission, it is assumed the user already set up the peripheral
    and master addresses with for the dma channel and activated the channel.
    For transmission, use the dma_set_m2p function to read from the memory to the peripheral.
    For reception, use the dma_set_p2m to read from the peripheral to the memory
*/

//simplex transmission function for the dma
int spi_dma_start_transmit(SPI_TypeDef *spiX, const DMA_Channel_TypeDef *dmaX){
    //following the spi dma communication procedure from page 1843 of the RM
    //error check the args
    if((spiX == NULL) || (dmaX == NULL)){
        return 1;
    }

    //if the dma channel is not null, check if it's active
    if((dmaX->CCR & DMA_CCR_EN) == 0){
        return 1;
    }

    //for the transmission, only enable the txdamen
    spiX->CR2 |= SPI_CR2_TXDMAEN; //this will make the event
    enable_spi(spiX); //enable the spi

    return 0;
}
//simplex reception function for the dma
int spi_dma_start_receive(SPI_TypeDef *spiX, const DMA_Channel_TypeDef *dmaX){
    //following the spi dma communication procedure from page 1843 of the RM
    //error check the args
    if((spiX == NULL) || (dmaX == NULL)){
        return 1;
    }

    //if the dma channel is not null, check if it's active
    if((dmaX->CCR & DMA_CCR_EN) == 0){
        return 1;
    }

    //for the reception, only enable the rxdamen
    spiX->CR2 |= SPI_CR2_RXDMAEN; //this will make the event
    enable_spi(spiX); //enable the spi

    return 0;
}

int spi_dma_close_transmit(SPI_TypeDef *spiX, const DMA_Channel_TypeDef *dmaX){
    //following the spi dma communication procedure from page 1843 of the RM
    //error check the args
    if((spiX == NULL) || (dmaX == NULL)){
        return 1;
    }

    //to close transmission, the channel should not be active
    if(dmaX->CCR & DMA_CCR_EN){
        return 1;
    }

    //disable the spi
    if(disable_spi(spiX) == 1){
        return 1;
    }

    //clear the txdmaen bit
    spiX->CR2 &= ~SPI_CR2_TXDMAEN;

    return 0;
}

int spi_dma_close_receive(SPI_TypeDef *spiX, const DMA_Channel_TypeDef *dmaX){
    //following the spi dma communication procedure from page 1843 of the RM
    //error check the args
    if((spiX == NULL) || (dmaX == NULL)){
        return 1;
    }

    //to close transmission, the channel should not be active
    if(dmaX->CCR & DMA_CCR_EN){
        return 1;
    }

    //disable the spi
    if(disable_spi(spiX) == 1){
        return 1;
    }

    //clear the rxdmaen bit
    spiX->CR2 &= ~SPI_CR2_RXDMAEN;

    return 0;
}

int spi_dma_start_transfer(SPI_TypeDef *spiX, const DMA_Channel_TypeDef *rx_dmaX, const DMA_Channel_TypeDef *tx_dmaX){
    //error check the args
    if((spiX == NULL) || (rx_dmaX == NULL) || (tx_dmaX == NULL)){
        return 1;
    }

    //to start the transfer, both channels should be active
    if(((rx_dmaX->CCR & DMA_CCR_EN) == 0) || ((tx_dmaX->CCR & DMA_CCR_EN) == 0)){
        return 1;
    }

    //enable both dmaen bits for the rx and tx
    spiX->CR2 |= (SPI_CR2_RXDMAEN | SPI_CR2_TXDMAEN); //this will make the event
    enable_spi(spiX); //enable the spi

    return 0;
}

int spi_dma_close_transfer(SPI_TypeDef *spiX, const DMA_Channel_TypeDef *rx_dmaX, const DMA_Channel_TypeDef *tx_dmaX){
    //following the spi dma communication procedure from page 1843 of the RM
    //error check the args
    if((spiX == NULL) || (rx_dmaX == NULL) || (tx_dmaX == NULL)){
        return 1;
    }

    //to close the transfer, both channels should not be active
    if((rx_dmaX->CCR & DMA_CCR_EN) || (tx_dmaX->CCR & DMA_CCR_EN)){
        return 1;
    }

    //disable the spi
    if(disable_spi(spiX) == 1){
        return 1;
    }

    //clear both dmaen bits for the tx and rx
    spiX->CR2 &= ~(SPI_CR2_RXDMAEN | SPI_CR2_TXDMAEN);

    return 0;
}