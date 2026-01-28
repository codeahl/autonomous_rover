#include "scan.h"


void scan_init() {
    servo_init();
    adc_init();
    ping_init();
}

void scan(int angle, scan_values* scan_vals) {
    servo_move(angle);
    scan_vals->IR_raw_val = adc_read();
    scan_vals->sound_dist = ping_getDistance();
}
