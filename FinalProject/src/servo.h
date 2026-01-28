

#include <stdint.h>
#include <stdbool.h>
#include <inc/tm4c123gh6pm.h>


extern float left_val;
extern float right_val;

void servo_init(void);
float servo_move(uint16_t degrees);
void servo_cal(void);
int move_with_button(int position, int amount);
float get_waitCycles(int position);
