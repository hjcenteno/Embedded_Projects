/*
    Description:
        Checks the knob state machine without a knob. Bit 9 is s1, bit 8 is s2
        and bit 6 is the key, the same pins the frequency knob uses.
*/

//uses: lib/devices/knobs.c

#include "check.h"
#include "devices/knobs.h"

int main(void){
    KnobMachine km = {0};
    km.pinMasks = SET_PIN(9, S1_POS) | SET_PIN(8, S2_POS) | SET_PIN(6, KEY_POS);

    CHECK_EQ(transitionFrom_idle(&km, 0), idle);            //nothing active
    CHECK_EQ(transitionFrom_idle(&km, 1u << 9), cw);        //only s1
    CHECK_EQ(transitionFrom_idle(&km, 1u << 8), ccw);       //only s2
    CHECK_EQ(transitionFrom_idle(&km, 1u << 6), pressed);   //only the key
    return check_report();
}
