#include "Timer.h"
#include "lcd.h"
#include <math.h>

void adc_init(void);

uint16_t adc_read(void);

double raw_to_distance(uint16_t raw_val);
