#include "adc.h"


void adc_init(void) {
    SYSCTL_RCGCADC_R |= 0x01;
    SYSCTL_RCGCGPIO_R |= 0x02;
    GPIO_PORTB_AFSEL_R |= 0x10;
    GPIO_PORTB_DEN_R &= 0x7F;
    GPIO_PORTB_DIR_R &= 0x7F;
    GPIO_PORTB_AMSEL_R |= 0x10;


    ADC0_ACTSS_R &= ~ADC_ACTSS_ASEN0;

    ADC0_EMUX_R = ADC_EMUX_EM0_PROCESSOR;

    ADC0_SSMUX0_R|= 0x000A;

    ADC0_SSCTL0_R |= (ADC_SSCTL0_IE0 | ADC_SSCTL0_END0);
    ADC0_ISC_R |= ADC_ISC_IN0;

    ADC0_ACTSS_R |= ADC_ACTSS_ASEN0;
}

uint16_t adc_read(void) {
    ADC0_ACTSS_R &= ~ADC_ACTSS_ASEN0;
    ADC0_SSMUX0_R|= 0x000A;
    ADC0_ACTSS_R |= ADC_ACTSS_ASEN0;

    ADC0_PSSI_R |= ADC_PSSI_SS0;

    while((ADC0_RIS_R & ADC_RIS_INR0) == 0) {
        //wait until ready
    }

    ADC0_ISC_R = ADC_ISC_IN0;


    return ADC0_SSFIFO0_R;

}

double raw_to_distance(uint16_t raw_val) {
    double dist = (-3.5893 * pow(10, -8) * pow(raw_val, 3)) + (0.000202833 * pow(raw_val, 2)) + (-0.394662 * raw_val) + 279.4089;
    return dist;
}
