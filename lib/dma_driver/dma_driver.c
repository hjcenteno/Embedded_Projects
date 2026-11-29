/*
    Author: Henry Centeno
    Description:
        Implementation of the dma driver
*/

#include "dma_driver.h"

/*
    this function just sets the circ, minc, and pinc bits of the channel.
    enabling the channel will be enabled then disabled by the get functions.
    the set functions then sets the dir bit of the given channel
*/
int init_dma(DMA_Channel_TypeDef *dmaX, const bool circ, const bool minc, const bool pinc){
    //error check dmaX
    if(dmaX == NULL){
        return 1;
    }
    
    //ensure the chanel config register is clean
    dmaX->CCR = 0;
    
    if(circ){
        dmaX->CCR |= (DMA_CCR_CIRC);
    }

    if(minc){
        dmaX->CCR |= (DMA_CCR_MINC);
    }

    if(pinc){
        dmaX->CCR |= (DMA_CCR_PINC);
    }
    
    return 0;
}

/*
    Each set function will handle the channels by treating each channel as a linked list.
    It will set the next available channel from the head (channel 1)
*/

static int dma_channel_config(DMA_Channel_TypeDef *dmaX, const DMA_WordSize mSize, const DMA_WordSize pSize, const DMA_PL priority, const uint16_t ndtr){
    
    //clear the bits regarding the peripheral and memory and ensure the channel is disabled
    dmaX->CCR &= ~(
        DMA_CCR_EN | DMA_CCR_PL | DMA_CCR_MSIZE | 
        DMA_CCR_PSIZE | DMA_CCR_DIR | DMA_CCR_MEM2MEM
    );

    //configure the msize bits
    switch(mSize){
        case dma_byte: //00 = 8bits
            break;
        case dma_halfWord: //01 = 16 bits
            dmaX->CCR |= DMA_CCR_MSIZE_0;
            break;
        case dma_word: //10 = 32 bits
            dmaX->CCR |= DMA_CCR_MSIZE_1;
            break;
        default: //unknown word size
            return 1;
    }

    //configure the psize bits
    switch(pSize){
        case dma_byte: //00 = 8bits
            break;
        case dma_halfWord: //01 = 16 bits
            dmaX->CCR |= DMA_CCR_PSIZE_0;
            break;
        case dma_word: //10 = 32 bits
            dmaX->CCR |= DMA_CCR_PSIZE_1;
            break;
        default: //unknown word size
            return 1;
    }

    //configure the priority
    switch(priority){
        case dma_med: //med = 01
            dmaX->CCR |= DMA_CCR_PL_0;
            break;
        case dma_high: //high = 10
            dmaX->CCR |= DMA_CCR_PL_1;
            break;
        case dma_veryHigh: //very high = 11
            dmaX->CCR |= (DMA_CCR_PL_1 | DMA_CCR_PL_0);
            break;
        case dma_low: //low = 00
            break;
        default: //uknown priority
            return 1;
    }

    //write the number of transfers
    *(volatile uint16_t* )&dmaX->CNDTR = ndtr; //avoid an underflow bug

    return 0;
}

int dma_set_p2m(DMA_Channel_TypeDef *dmaX, const DMA_WordSize mSize, const DMA_WordSize pSize, const DMA_PL priority, const volatile void *maddr, const volatile void *paddr, const uint16_t ndtr){
    //peripheral to memory, dir = 0
    //error check args
    if((dmaX == NULL) || (maddr == NULL) || (paddr == NULL)){
        return 1;
    }

    //configure the channel
    if(dma_channel_config(dmaX, mSize, pSize, priority, ndtr) == 1){
        return 1;
    }
    
    //write the peripheral and memory addresses
    //clear the bits first
    dmaX->CMAR = 0;
    dmaX->CPAR = 0;
    
    dmaX->CMAR = (uint32_t)maddr; //treat the address as uint32
    dmaX->CPAR = (uint32_t)paddr;

    return 0;
}

int dma_set_m2p(DMA_Channel_TypeDef *dmaX, const DMA_WordSize mSize, const DMA_WordSize pSize, const DMA_PL priority, const volatile void *maddr, const volatile void *paddr, const uint16_t ndtr){
    //memory to peripheral, dir = 1
    //error check args
    if((dmaX == NULL) || (maddr == NULL) || (paddr == NULL)){
        return 1;
    }

    //configure the channel
    if(dma_channel_config(dmaX, mSize, pSize, priority, ndtr) == 1){
        return 1;
    }
    
    //write the peripheral and memory addresses
    //clear the bits first
    dmaX->CMAR = 0;
    dmaX->CPAR = 0;
    
    dmaX->CMAR = (uint32_t)maddr; //treat the address as uint32
    dmaX->CPAR = (uint32_t)paddr;

    //set the dir to 1
    dmaX->CCR |= DMA_CCR_DIR;

    return 0;
}

int dma_set_m2m(DMA_Channel_TypeDef *dmaX, const DMA_WordSize mSize, const DMA_WordSize pSize, const DMA_PL priority, const volatile void *src, const volatile void *dst, const uint16_t ndtr){
    //memory to memory
        
    //error check args
    if((dmaX == NULL) || (src == NULL) || (dst == NULL)){
        return 1;
    }

    //configure the channel
    if(dma_channel_config(dmaX, mSize, pSize, priority, ndtr) == 1){
        return 1;
    }
    
    //write the peripheral and memory addresses
    //clear the bits first
    dmaX->CMAR = 0;
    dmaX->CPAR = 0;

    /*
        when DIR is 0, the CPAR identifies the memory source address, 
        and CMAR identifies the destination address
    */
    dmaX->CPAR = (uint32_t)src;
    dmaX->CMAR = (uint32_t)dst; 

    //set the mem2mem bit high
    dmaX->CCR |= DMA_CCR_MEM2MEM;
    dmaX->CCR &= DMA_CCR_CIRC; //mem2mem and circ must NOT be set high at the same time

    return 0;
}


/*
    Each get function will start the transfers and handled enabling/disabling the channels
*/

int dma_get_p2m(DMA_Channel_TypeDef *dmaX, const DMA_WordSize mSize, const DMA_WordSize pSize, const DMA_PL priority, const volatile void *maddr, const volatile void *paddr){
    //peripheral to memory
}

int dma_get_m2p(DMA_Channel_TypeDef *dmaX, const DMA_WordSize mSize, const DMA_WordSize pSize, const DMA_PL priority, const volatile void *maddr, const volatile void *paddr){
    //memory to peripheral
}

int dma_get_m2m(DMA_Channel_TypeDef *dmaX, const DMA_WordSize mSize, const DMA_WordSize pSize, const DMA_PL priority, const volatile void *maddr, const volatile void *paddr){
    //memory to memory
}
