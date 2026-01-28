#include "lcd.h"
#include "movement.h"
#include "open_interface.h"
#include "main.h"
#include "uart-interrupt.h"
#include <math.h>

void control_movement(int f, int b, int l, int r) {
    if(f) {
        oi_setWheels(150, 150);  // Move forward

    } 
    else if(b) {
        oi_setWheels(-150, -150); // Move backward
    }
    else if(l) {
        oi_setWheels(75, -75); // Turn left
    }
    else if(r) {
        oi_setWheels(-75, 75); // Turn right
    }
    else {
        oi_setWheels(0, 0);  // Stop
    }
    timer_waitMillis(50);
}

double move_forward(oi_t *sensor_data, double distance_mm) {
    double sum = 0; // distance member in oi_t struct is type double
    oi_setWheels(300,300); //move forward at full speed





    while (sum < distance_mm) {

    oi_update(sensor_data);
    sum += sensor_data -> distance; // use -> notation since pointer
    }

    oi_setWheels(0,0);
    lcd_printf("Moved %lf mm", sum);



    return sum;

}

double move_backwards(oi_t *sensor_data, double distance_mm) {
    double sum = 0; // distance member in oi_t struct is type double
    oi_setWheels(-150,-150); //move forward at full speed

    distance_mm *= -1;

    while (sum > distance_mm) {
    oi_update(sensor_data);
    sum += sensor_data -> distance; // use -> notation since pointer
    }

    lcd_printf("Moved %lf mm", sum);


    oi_setWheels(0,0); //stops wheels


    return sum;

}



double turn_left(oi_t *sensor_data, double degrees) {
    double sum = 0; // distance member in oi_t struct is type double
       oi_setWheels(100,-100); //move forward at full speed


       int errorCorrection = 0;



       while (sum < degrees - errorCorrection) {
       oi_update(sensor_data);
       sum += sensor_data -> angle; // use -> notation since pointer
       }

       lcd_printf("Turned Left %0.2lf degrees", sum);

       oi_setWheels(0,0); //stops wheels


       return sum;
}

double turn_right(oi_t *sensor_data, double degrees) {
    oi_init(sensor_data);

    double sum = 0; // distance member in oi_t struct is type double
           oi_setWheels(-100,100); //move forward at full speed

           int errorCorrection = 0;

           degrees *= -1;

           while (sum > degrees + errorCorrection) {
           oi_update(sensor_data);
           sum += sensor_data -> angle; // use -> notation since pointer
           }

           lcd_printf("Turned Right %0.2lf degrees", -1*sum);

           oi_setWheels(0,0); //stops wheels


           return sum;
}

