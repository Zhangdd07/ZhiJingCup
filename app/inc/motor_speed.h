//
// Created by 15594 on 2026/11/11.
//

#ifndef COMPETATION_MOTOR_SPEED_H
#define COMPETATION_MOTOR_SPEED_H

#include "../../bsp/inc/bsp_motor.h"

#define GEAR_RATIO 35
#define FEEDBACK 11
#define DELTA_TIME 50 //每次测速的Δt（ms）
#define PI 3.1415926f
#define R 0.03f

extern float total_distance[4];

extern float distance[4];
extern float velocity[4];

extern volatile int32_t Pulse[4];

void MotorSpeed_Calculation(uint8_t i);
void MotorSpeed_UpdateAll(void);

#endif //COMPETATION_MOTOR_SPEED_H
