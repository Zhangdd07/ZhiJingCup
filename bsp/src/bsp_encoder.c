//
// Created by 15594 on 2026/11/11.
//

#include "../inc/bsp_encoder.h"

#include "stm32f1xx_hal.h"

static const float feedback_per_lap = (float)GEAR_RATIO * (float)FEEDBACK;


volatile int32_t Pulse[4] = {0,0,0,0};
float total_distance[4];
float distance[4];
float velocity[4];

static uint32_t time[4] = {0,0,0,0};

void MotorSpeed_Calculation(uint8_t i) {
    uint32_t now,dt;
    int32_t p;
    if (i >= 4) return;

    now = HAL_GetTick();
    if ((HAL_GetTick() - time[i]) < DELTA_TIME) return;

    __disable_irq();
    p = Pulse[i];
    Pulse[i] = 0;
    __enable_irq(); //脉冲清零时关闭中断，避免干扰

    dt = now - time[i];
    time[i] = now;

    distance[i] = (float)p * 2 * PI * R / feedback_per_lap;
    velocity[i] = distance[i] / (float)dt * 1000.0f;
    total_distance[i] += distance[i] ;

}

void MotorSpeed_UpdateAll(void) /*调用UpdateAll即可计算所有轮子速度*/
{
    uint8_t i;
    for (i = 0; i < 4; i++) {
        MotorSpeed_Calculation(i);
    }
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
    if (GPIO_Pin == GPIO_PIN_11) {
        if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_12) == GPIO_PIN_SET) Pulse[0]++;
        else Pulse[0]--;
    }else if (GPIO_Pin == GPIO_PIN_14) {
        if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == GPIO_PIN_SET) Pulse[1]--;
        else Pulse[1]++;
    }else if (GPIO_Pin == GPIO_PIN_15) {
        if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_8) == GPIO_PIN_SET) Pulse[2]++;
        else Pulse[2]--;
    }else if (GPIO_Pin == GPIO_PIN_13) {
        if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_14) == GPIO_PIN_SET) Pulse[3]++;
        else Pulse[3]--;
    }
}
