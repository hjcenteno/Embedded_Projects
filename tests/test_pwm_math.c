//uses: lib/system_time/timx_utils.c

#include "check.h"
#include "system_time/timx_utils.h"

int main(void){
    CHECK_EQ(setTimARR(1000), 999); //normal
    CHECK_EQ(setTimARR(2000), 499); //normal
    CHECK_EQ(setTimARR(10000), 99); //fastest the knob allows
    CHECK_EQ(setTimARR(1), 999999); //slowest
    CHECK_EQ(setTimARR(0), 999999); //too low, treated as 1 Hz
    CHECK_EQ(setTimARR(2000000), 0); //too high, treated as 1 MHz
 
    TIM_TypeDef tim = {0};
    tim_setup_pwm(&tim, 2000);
    CHECK_EQ(tim.ARR, 499);
    CHECK(tim.CR1 & TIM_CR1_ARPE);
 
    //a cycle is ARR + 1 = 500 ticks
    tim.ARR = 499;
    CHECK_EQ(update_pwm_dutyCycle(&tim, 0), 0);
    CHECK_EQ(update_pwm_dutyCycle(&tim, 50), 250);
    CHECK_EQ(update_pwm_dutyCycle(&tim, 100), 500); //always on
 
    return check_report();
}