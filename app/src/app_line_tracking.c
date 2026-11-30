
#include "../inc/app_line_tracking.h"
#include "../inc/app_motor.h"
#include "../../Core/Inc/main.h"        /* HAL_GetTick() */

void Track_line(void) {

    uint8_t val = Read_Tracking();

    if (val == 0B11011) {
        Car_Forward();
    }else if (val == 0B11001&&val==0B11101&&val == 0B11110&&val == 0B11000) {
        Car_TurnRight();
    }else if (val == 0B10011&&val==0B10111&&val == 0B01111) {
        Car_TurnLeft();
    }else if (val == 0B11111) {
        Car_Forward();
    }
}