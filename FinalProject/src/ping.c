/**
 * Driver for ping sensor
 * @file ping.c
 * @author
 */

#include "ping.h"
#include "Timer.h"
#include "lcd.h"

// Global shared variables
// Use extern declarations in the header file

volatile uint32_t g_start_time = 0;
volatile uint32_t g_end_time = 0;
volatile uint8_t g_overflow = 0;
volatile enum{LOW, HIGH, DONE} g_state = LOW; // State of ping echo pulse
int overflows;
unsigned long clock_width_diff;
int distance_cm;

void ping_init (void){

       // initialize clock for port B
       SYSCTL_RCGCGPIO_R |= 0x02;

       // initialize direction for PB3 to output
       GPIO_PORTB_DIR_R |= 0x08;

       // configure alternate function for PB3
       GPIO_PORTB_AFSEL_R |= 0x08;

       // initialize digital enable for PB3
       GPIO_PORTB_DEN_R |= 0x08;

       GPIO_PORTB_PCTL_R &= ~(0xF << 12);
       GPIO_PORTB_PCTL_R |= (0x7 <<12);

       // enable system clock
       SYSCTL_RCGCTIMER_R |= 0x08;

       // disable timer B
       TIMER3_CTL_R &= 0x7F;

       // initialize GPTMCTL, timer features
       TIMER3_CTL_R |= 0xC00;

       TIMER3_CFG_R |= 0x00000004;

       // initialize GPTMTBMR, controls timer mode
       TIMER3_TBMR_R |= 0x00000007;
       TIMER3_TBMR_R |= 0b10000;

       TIMER3_TBPR_R = 0xFF;

       TIMER3_TBILR_R = 0xFFFF;

       TIMER3_ICR_R =  (TIMER_ICR_TBTOCINT | TIMER_ICR_CBECINT);
       TIMER3_IMR_R |= 0x00000400; //enable TIMER3 interrups
       NVIC_EN1_R = 0x00000010; //enable the interrupt register on the NVIC

       IntRegister(INT_TIMER3B, TIMER3B_Handler);
       IntMasterEnable(); // enable global interrupts

    TIMER3_CTL_R |= 0x00000100;   //Enables TIMER3B
}

void ping_trigger (void){
    g_state = LOW;
    // Disable timer and disable timer interrupt
    TIMER3_CTL_R &= ~0x100;
//    TIMER3_IMR_R &= ~(0x00000400);
    GPIO_PORTB_AFSEL_R &= ~0x08;

    GPIO_PORTB_DIR_R |= 0x08; // set PB3 as output
    GPIO_PORTB_DATA_R |= 0x08;
    timer_waitMicros(5); //wait
    GPIO_PORTB_DATA_R &= ~0x08;
    GPIO_PORTB_DIR_R &= ~0x08; // set PB3 as input

    // Clear an interrupt that may have been erroneously triggered
    TIMER3_ICR_R = 0x00000400;
    // Re-enable alternate function, timer interrupt, and timer
    GPIO_PORTB_AFSEL_R |= 0x08;
//    TIMER3_IMR_R |= 0x00000400;
    TIMER3_CTL_R |= 0x100;

    while (g_state != DONE)
        {

        }
}

void TIMER3B_Handler(void){
    if(TIMER3_MIS_R & 0x00000400) {
            if(g_state == LOW)
            {
//                lcd_printf("Test1");
                //captures time of rising edge
                g_start_time = TIMER3_TBR_R;

                g_state = HIGH;
            }
            else if(g_state == HIGH)
            {
//                lcd_printf("Test2");
                //clear capture interrupt flag
                g_end_time = TIMER3_TBR_R;
                g_state = DONE;

                if(g_start_time > g_end_time) {
                    g_overflow = 1;  // Timer wrapped around
                  }
                //disable timerB
                TIMER3_CTL_R &= ~0x00000100;
            }
           TIMER3_ICR_R = 0x0400;
        }
}

unsigned long ping_getDistance(void){
    ping_trigger();
    timer_waitMillis(100);
    distance_cm = calcDist();
    return distance_cm;
}

int get_widthClockCycles(void) {
    return clock_width_diff;
}

int get_widthMillis(void) {
    return (clock_width_diff / 16000000) * 1000;
}

int get_overflow(void) {
    overflows += (g_end_time < g_start_time);
    return overflows;
}

void calcWidth(void) {
    if(g_overflow) {
        clock_width_diff = g_end_time + (0xFFFFFF - g_start_time);
    } else {
        clock_width_diff = g_end_time - g_start_time;
    }
    g_overflow = 0;
}

unsigned long calcDist(void) {
    calcWidth();
    return (clock_width_diff/16000000.00 * 34000.00) / 2.00;
}






