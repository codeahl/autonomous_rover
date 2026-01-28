#include "main.h"

unsigned char song_notes[16] = {
    52, 55, 57, 0, 57, 59, 64, 0,
    52, 55, 57, 0, 57, 59, 64, 0
};

unsigned char song_durations[16] = {
    12, 12, 12, 8, 12, 12, 12, 8,
    12, 12, 12, 8, 12, 12, 16, 16
};

volatile int forward_state = 0;
volatile int backward_state = 0;
volatile int left_state = 0;
volatile int right_state = 0;
volatile int halted = 0;

volatile float accumulated_distance = 0.0;
volatile float accumulated_angle = 0.0;
volatile int tracking_active = 0;

int main(void) {
    oi_t *sensor_data = oi_alloc();
    oi_init(sensor_data);
    timer_init();
    lcd_init();
    scan_init();
    scan_values scan_vals;
    uart_interrupt_init();

    scanned_object obj_arr[10];
    int obj_index;
    int checking_sensors = 0;

    char puttyBuffer[100];
    left_val = 1.7167;
    right_val = 6933;
    lcd_printf("Preparing...");
    timer_waitMillis(2000);
    char dist_msg[100];
    char angle_msg[100];

    int loop_counter = 0;
    int turn_l_scale = 1;
    int turn_r_scale = 1.013;

    // main loop, handles sensor checks, commands, and movement
    while(1) {
        //enable sensor checking
        if(checking_sensors) {
            checkSensors(sensor_data);
//            print_cliffs(sensor_data);
        }

        // Handle emergency stop
        if (halted) {
            if (command_flag && command_byte == 'r') {
                halted = 0;
                command_flag = 0;
                lcd_printf("Resumed");
            }
            continue;
        }

        // handle the incoming commands from uart
        if(command_flag) {
            switch(command_byte) {
                case 'w':
                    forward_state = 1;
                    accumulated_distance = 0.0;
                    tracking_active = 1;
                    break;
                case 'W':
                    forward_state = 0;
                    tracking_active = 0;
                    command_flag = 0;
                    goto key_up;
                case 's':
                    backward_state = 1;
                    accumulated_distance = 0.0;
                    tracking_active = 1;
                    break;
                case 'S':
                    backward_state = 0;
                    tracking_active = 0;
                    command_flag = 0;
                    goto key_up;
                case 'a':
                    left_state = 1;
                    accumulated_angle = 0.0;
                    tracking_active = 1;
                    break;
                case 'A':
                    left_state = 0;
                    tracking_active = 0;
                    command_flag = 0;
                    goto key_up;
                case 'd':
                    right_state = 1;
                    accumulated_angle = 0.0;
                    tracking_active = 1;
                    break;
                case 'D':
                    right_state = 0;
                    tracking_active = 0;
                    command_flag = 0;
                    goto key_up;
                case 'm':
                    lcd_printf("Scanning...");
                    obj_index = scanStuff(scan_vals, obj_arr);
                    break;
                case 't':
                    lcd_printf("Destination Reached");
                    oi_loadSong(0, 16, song_notes, song_durations);
                    oi_play_song(0);
                    timer_waitMillis(3000);
                    break;
                case 'g':
                    checking_sensors = 1;
                    break;
                case 'p':
                    uart_sendStr("DISCONNECT\n");
                    goto exit_loop;
                default:
                    break;
            }
            command_flag = 0;
            lcd_printf("F:%d B:%d L:%d R:%d", forward_state, backward_state, left_state, right_state);
        }

        //movement tracking for GUI
        if(tracking_active) {
            key_up:
            oi_update(sensor_data);
            if(left_state) {
                accumulated_distance = sensor_data->distance;
                accumulated_angle = (sensor_data->angle) * turn_l_scale;
            }
            else {
                accumulated_distance = sensor_data->distance;
                accumulated_angle = (sensor_data->angle) * turn_r_scale;
            }

            sprintf(angle_msg, "TURNED:%.2f| deg\nMOVED;%.2f^ mm\n", accumulated_angle, accumulated_distance);
            uart_sendStr(angle_msg);
        }
        control_movement(forward_state, backward_state, left_state, right_state);
        loop_counter++;
    }

exit_loop:
    lcd_printf("Disconnecting...");
    oi_free(sensor_data);
    return 0;
}

// Prints scan data over UART
void print(int index, scan_values scanData) {
    char buffer[50];
    sprintf(buffer, "SCAN:%d,%d\n", index, scanData.IR_raw_val);
    uart_sendStr(buffer);
}

// Performs 180-degree scan and detects objects
int scanStuff(scan_values scanData, scanned_object *objArr) {
    int object_indx = 0;
    int start_obj = 0;
    int end_obj = 0;
    bool scanning_obj = false;
    float current_dist = 2000;
    float prev_dist = 2000;
    float prev_prev_dist = 2000;

    scan_values averages[10];
    int averages_size = sizeof(averages) / sizeof(averages[0]);

    int i;
    int j;
    for (i = 0; i <= 180; i+= 1) {
        servo_move(i);
        for(j = 0; j < averages_size; j++) {
            averages[j].IR_raw_val = adc_read();
        }
        scanData = average_scan(averages, averages_size);

        print(i, scanData);

        prev_prev_dist = prev_dist;
        prev_dist = current_dist;
        current_dist = scanData.IR_raw_val;

        int obj_threshold = 1000;

        if(!scanning_obj) {
            if(current_dist > obj_threshold) {
                start_obj = i;
                char puttyBuffer[30];
                sprintf(puttyBuffer,"START ANGLE %d\n\r", start_obj);
                uart_sendStr(puttyBuffer);
                scanning_obj = true;
            }
        }
        else {
            if(current_dist < obj_threshold && prev_dist < obj_threshold && prev_prev_dist < obj_threshold) {
                end_obj = i - 3;
                char puttyBuffer[30];
                sprintf(puttyBuffer,"END ANGLE %d\n\r", end_obj);
                uart_sendStr(puttyBuffer);
                scanning_obj = false;
                objArr[object_indx].radial_width = end_obj - start_obj;
                objArr[object_indx].midpoint = (start_obj + end_obj) / 2;
                object_indx++;
            }
        }
    }
    char obj_msg[100];
    for(i = 0; i < object_indx; i++) {
        scan(objArr[i].midpoint, &scanData);
        timer_waitMillis(300);
        scan(objArr[i].midpoint, &scanData);
        objArr[i].obj_distance = scanData.sound_dist;
        objArr[i].linear_width = calc_linear_width(objArr[i].radial_width, objArr[i].obj_distance);
        sprintf(obj_msg, "OBJ:%.2f,%d,%.2f\n",
                objArr[i].obj_distance,
                objArr[i].midpoint,
                objArr[i].linear_width);
        uart_sendStr(obj_msg);
    }

    return object_indx;
}

// Averages multiple sensor readings for noise reduction
scan_values average_scan(scan_values avg_arr[], int size) {
    scan_values avgeraged_obj;
    int ir_sum = 0;
    int ping_sum = 0;
    int i;
    for(i = 0; i < size; i++) {
        ir_sum += avg_arr[i].IR_raw_val;
        ping_sum += avg_arr[i].sound_dist;
    }

    avgeraged_obj.IR_raw_val = (int) ir_sum / size;
    avgeraged_obj.sound_dist = ping_sum / size;
    return avgeraged_obj;
}

// Calculates linear width from angular width and distance
float calc_linear_width(int degree, float dist) {
    float angle_rad = degree * (M_PI / 180.00);
    return angle_rad * dist;
}

// Checks all safety sensors and triggers emergency stop if needed
void checkSensors(oi_t *sensor_data) {
    int frontLeftVal = 2600;
    int frontRightVal = 2600;
    int leftVal = 2600;
    int rightVal = 2600;
    if (sensor_data->cliffFrontLeftSignal > frontLeftVal || sensor_data->cliffFrontRightSignal > frontRightVal ||
        sensor_data->cliffRightSignal > rightVal || sensor_data->cliffLeftSignal > leftVal) {
        uart_sendStr("ERR:b|");
        char angle_msg[100];
        reset_states(sensor_data);
        halted = 1;
        move_backwards(sensor_data, 50);
        sprintf(angle_msg, "TURNED:%.2f| deg\nMOVED;%.2f^ mm\n", 0.0, -50.0);
        uart_sendStr(angle_msg);
    }
    else if (sensor_data->cliffFrontLeftSignal < 500 || sensor_data->cliffFrontRightSignal < 500 ||
        sensor_data->cliffRightSignal < 500 || sensor_data->cliffLeftSignal < 500){
        uart_sendStr("ERR:h|");
        char angle_msg[100];
        reset_states(sensor_data);
        halted = 1;
        move_backwards(sensor_data, 50);
        sprintf(angle_msg, "TURNED:%.2f| deg\nMOVED;%.2f^ mm\n", 0.0, -50.0);
        uart_sendStr(angle_msg);
    }
    else if (sensor_data->bumpRight) {
        reset_states(sensor_data);
        uart_sendStr("ERR:r|");
        halted = 1;
        move_backwards(sensor_data, 50);
        char angle_msg[100];
        sprintf(angle_msg, "TURNED:%.2f| deg\nMOVED;%.2f^ mm\n", 0.0, -50.0);
        uart_sendStr(angle_msg);
    }
    else if (sensor_data->bumpLeft) {
        reset_states(sensor_data);
        uart_sendStr("ERR:l|");
        halted = 1;
        move_backwards(sensor_data, 50);
        char angle_msg[100];
        sprintf(angle_msg, "TURNED:%.2f| deg\nMOVED;%.2f^ mm\n", 0.0, -50.0);
        uart_sendStr(angle_msg);
    }
}

// Resets all movement states and stops motors
void reset_states(oi_t *sensor_data) {
    oi_setWheels(0,0);
    forward_state = 0;
    backward_state = 0;
    left_state = 0;
    right_state = 0;
    tracking_active = 0;
    sensor_data->bumpLeft = 0;
    sensor_data->bumpRight = 0;

    sensor_data->cliffFrontLeft = 2000;
    sensor_data->cliffFrontRight = 2000;
    sensor_data->cliffRight = 2000;
    sensor_data->cliffLeft = 2000;
}

// Prints current cliff sensor values for debugging
void print_cliffs(oi_t *sensor_data) {
    char angle_msg[100];
    sprintf(angle_msg, "LEFTFRONT:%d\n", sensor_data->cliffFrontLeftSignal);
    uart_sendStr(angle_msg);
    sprintf(angle_msg, "RIGHTFRONT:%d\n", sensor_data->cliffFrontRightSignal);
    uart_sendStr(angle_msg);
    sprintf(angle_msg, "LEFT:%d\n", sensor_data->cliffLeftSignal);
    uart_sendStr(angle_msg);
    sprintf(angle_msg, "RIGHT:%d\n", sensor_data->cliffRightSignal);
    uart_sendStr(angle_msg);
}
