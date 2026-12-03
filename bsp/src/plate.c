//
// Created by 15594 on 2026/12/1.
//
#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_tim.h"
#include "tim.h"
#include "usart.h"
#include "../inc/plate.h"


int plate[3] = {60, 150, 245};

// 串口1收到的数据帧：0xAA，物料顺序。
static uint8_t plateData[1] = {0};

void plateInit(void)
{
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, plate[0]);   // 上电先回1号位
    HAL_UART_Receive_IT(&huart1, plateData, 1);
}

void TurnPlate(int num)
{
    switch(num) {
        case 1: __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, plate[0]); break;
        case 2: __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, plate[1]); break;
        case 3: __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, plate[2]); break;
        default: break;
    }
}

void Plate_Receive(void)
{
    if (plateData[0] == 0xAA) {
        TurnPlate(plateData[0]);
    }

    HAL_UART_Receive_IT(&huart1, plateData, 1);
}
