#include "Timer.h"
#include "lcd.h"
#include "uart-interrupt.h"
#include "open_interface.h"
#include "movement.h"
#include "scan.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int midpoint;
    float obj_distance;
    float linear_width;
    int radial_width;
    char obj_type[10];
} scanned_object;


extern float pos_x, pos_y, current_angle;

extern volatile int forwards_state;
extern volatile int backward_state;
extern volatile int left_state;
extern volatile int right_state;

extern volatile float accumulated_distance;
extern volatile float accumulated_angle;
extern volatile int tracking_active;

int main_init();

void print(int index, scan_values scanData);

int scanStuff(scan_values scanData, scanned_object *objArr);

scan_values average_scan(scan_values avg_arr[], int size);

float calc_linear_width(int degree, float dist);

void checkSensors(oi_t *sensor_data);

void reset_states(oi_t *sensor_data);

void print_cliffs(oi_t *sensor_data);
