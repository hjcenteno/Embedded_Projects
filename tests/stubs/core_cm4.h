/*
    Description:
        Stands in for ARM's core_cm4.h when the tests are built on a PC. The real
        one has ARM instructions that a PC compiler can't build.
 
        stm32g474xx.h includes this file, so the tests get the real chip header
        (TIM_TypeDef, TIM_CR1_ARPE, ...) with only the processor part faked.
 
        The registers do not exist on a PC. TIM2->ARR = 5 compiles, but it stops
        the test. Pass a fake timer instead:
            TIM_TypeDef tim = {0};
            tim_setup_pwm(&tim, 2000);
*/
 
#ifndef CORE_CM4_STUB_H
#define CORE_CM4_STUB_H
 
#include <stddef.h>
#include <stdint.h>
 
#define __I volatile const
#define __O volatile
#define __IO volatile
#define __IM volatile const
#define __OM volatile
#define __IOM volatile
 
#endif