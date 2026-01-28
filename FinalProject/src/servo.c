/**
 * Driver for servo
 * @file servo.c
 * @author
 */

#include "servo.h"
#include "Timer.h"
#include "lcd.h"
#include "button.h"

extern float left_val = 1.0;
extern float right_val = 16000;


void servo_init(void) {

    SYSCTL_RCGCGPIO_R |= 0b10;
        SYSCTL_RCGCTIMER_R |= 0b0010;

        GPIO_PORTB_AFSEL_R |= 0b100000;     // Enable alternate function on PB5
        GPIO_PORTB_PCTL_R &= ~0xFFFFFFF;    // Clear PCTL bits for PB5
        GPIO_PORTB_PCTL_R |= (0x7 << 20);   // Set PB5 to T1CCP1 (0x7)
        GPIO_PORTB_DEN_R |= 0b100000;       // Enable digital function on PB5
        GPIO_PORTB_DIR_R |= 0b100000;       // Set PB5 as output

        TIMER1_CTL_R &= ~0x100;         // disable selected timer
        TIMER1_CFG_R = 0x4;             // setup all timers as 16 bit default
      //  TIMER1_TBMR_R |= 0x2;           // Set Periodic, edge count, and PWM mode
        TIMER1_TBMR_R |= 0b1010;        // Set Periodic, edge count, and PWM mode
        TIMER1_TBPR_R = 0x04;          // Writes prescale value
        TIMER1_TBILR_R = 0xE200;       // Loads timer start value
        TIMER1_TBPMR_R |= 0x04;
        TIMER1_CTL_R |= 0x100;          // enable timer


}

float servo_move(uint16_t degrees) {      // disable selected timer
    timer_waitMillis(100);

    float waitCycles = (degrees/180.0)*16000*(left_val) + right_val;//scale value gotten from 180 degree point, offset from 0 degree
    uint16_t matchValue = 0xE200 - waitCycles;
    TIMER1_TBMATCHR_R = matchValue;        // enable timer
    return waitCycles;
}


void servo_cal(void) {
    right_val = 0;
    int current_position = 90;
    servo_move(90);

    int right_val_state = 0;
    float temp_right_val;
    float temp_left_val;
    lcd_printf("Move to 0 degees and press 4.");

    while(1) {
        int button = button_getButton();

        if (button == 1) {
            current_position = move_with_button(current_position, 3);  // Move right
        }
        else if (button == 2) {
            current_position = move_with_button(current_position, -3); // Move left
        }
        // Handle calibration button
        else if (button == 4) {
            if (!right_val_state) {
                temp_right_val = get_waitCycles(current_position);
                right_val_state = 1;
                lcd_printf("Move to 180 deg and press 4");
            } else {
                temp_left_val = get_waitCycles(current_position);
                break;
            }
            //debounce
            while(button_getButton() == 4) {
                timer_waitMillis(10);
            }
        }

        // delay to not overload servo
        timer_waitMillis(50);
    }
                 //setting right and left vals with calculation
                 right_val = temp_right_val;
                 left_val = (temp_left_val - temp_right_val)/16000.0;
                 lcd_printf("Servo calibrated!\nRight val = %.0lf\nLeft val = %.4lf", right_val, left_val);
}

int move_with_button(int position, int amount) {
    float waitCycles;
    waitCycles = servo_move(position + amount);
    position += amount;
    lcd_printf("Value: %0.2lf\nDegree: %d", waitCycles, position);
    return position;
}

float get_waitCycles(int position) {
    float waitCycles = servo_move(position);
    return waitCycles;
}




