/*
    Author: Henry Centeno
    Description:
        The purpose of this project is to see how the frequency and duty cycle affect the
        pwm signal. The inspiration of this project came from pwm_test where Iw as playing around
        with the values, so this project will let me play with those values with ky 040 ec11 rotary
        encodes. The values of the signal will be displayed on a tft 160 x 128 display in 16bit color
        through SPI. 

    Display:
    Components | pin | peripheral
        cs | d10 | pb6
        reset | d12 | pa6
        a0 | d9 | pc7
        sda | d11  | pa7
        sck | d13 | pa5
        
    Frequency knob
    components | pin | peripheral
        cs | d10 | pb6
        reset | d12 | pa6
        a0 | d9 | pc7
        sda | d11  | pa7
        sck | d13 | pa5

    Duty Cycle knob
    Components | pin | peripheral
        s1     | CN10.12 | pa12
        s2     | CN10.14 | pa11
        key    | CN10.21 | pa9
*/
