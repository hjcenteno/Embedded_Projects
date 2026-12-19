#include "common_includes.h"

void swap_deep(uint8_t *a, uint8_t *b, uint32_t sizeof_A, uint32_t sizeof_B){
    uint32_t iter = (sizeof_A == sizeof_B) ? sizeof_A : 0; //only swap if their sizes match

    //swap the bytes
    for(uint32_t i = 0; i < iter; i++){
        uint8_t tmp = a[i];
        a[i] = b[i];
        b[i] = tmp;
    }
}