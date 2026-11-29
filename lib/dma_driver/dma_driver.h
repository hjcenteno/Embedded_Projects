/*
    Author: Henry Centeno
    Description:
        This driver configures the dma channels as such:
            peripheral to memory: dir = 0
            memory to peripheral: dir = 1
            memory to memory: clears the circ bit
*/

#ifndef DMA_DRIVER_H
#define DMA_DRIVER_H

#include "common_includes/common_includes.h"

typedef enum dma_pl_t : uint8_t{
    dma_low,
    dma_med,
    dma_high,
    dma_veryHigh
}DMA_PL;

typedef enum dma_ws_t : uint8_t{
    dma_word, //32 bit
    dma_halfWord, //16 bit
    dma_byte //8 bit
}DMA_WordSize;


/*
    this function just sets the circ, minc, and pinc bits of the channel.
    enabling the channel will be enabled then disabled by the get functions.
    the set functions then sets the dir bit of the given channel
*/
int init_dma(DMA_Channel_TypeDef *dmaX, const bool circ, const bool minc, const bool pinc);

int dma_set_p2m(DMA_Channel_TypeDef *dmaX, const DMA_WordSize mSize, const DMA_WordSize pSize, const DMA_PL priority, const volatile void *maddr, const volatile void *paddr, const uint16_t ndtr); //peripheral to memory
int dma_set_m2p(DMA_Channel_TypeDef *dmaX, const DMA_WordSize mSize, const DMA_WordSize pSize, const DMA_PL priority, const volatile void *maddr, const volatile void *paddr, const uint16_t ndtr); //memory to peripheral
int dma_set_m2m(DMA_Channel_TypeDef *dmaX, const DMA_WordSize mSize, const DMA_WordSize pSize, const DMA_PL priority, const volatile void *src, const volatile void *dst, const uint16_t ndtr); //memory to memory

/*
    For starting the dma transfers, the corresponding channel is just enabled.
    Disabling will be the responsibility of the caller. The interrupts can be used
    to disable the dma on an interrupt wherein the caller defines which interrupt 
    will do so
*/

static inline void dma_transfer_activate(DMA_Channel_TypeDef *dmaX, const bool teie, const bool htie, const bool tcie){
    //activate the corresponding interrupt bits
    //ensure a clean slate before activating the channel
    dmaX->CCR &= ~(DMA_CCR_TEIE | DMA_CCR_HTIE | DMA_CCR_TCIE | DMA_CCR_EN);

    if(teie){ //error interrupt
        dmaX->CCR |= DMA_CCR_TEIE;
    }

    if(htie){ //half transfer interrupt
        dmaX->CCR |= DMA_CCR_HTIE;
    }

    if(tcie){ //complete transfer interrupt
        dmaX->CCR |= DMA_CCR_TCIE;
    }

    dmaX->CCR |= DMA_CCR_EN;
}

#endif