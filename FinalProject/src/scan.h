

#include <stdint.h>
#include <stdbool.h>
#include <inc/tm4c123gh6pm.h>
#include <math.h>
#include "lcd.h"
#include "Timer.h"
#include <string.h>
#include "uart-interrupt.h"
#include "ping.h"
#include "adc.h"
#include "servo.h"


typedef struct{
    float sound_dist;  // Distance in cm from PING sensor (cyBOT_Scan returns -1.0 if PING is not enabled)
    int IR_raw_val;    // Raw ADC value from IR sensor (cyBOT_Scan returns -1 if IR is not enabled)
} scan_values;


void scan_init();

void scan(int angle, scan_values* scan_vals);
