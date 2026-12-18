//
// Created by 15594 on 2026/12/1.
//
#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_tim.h"
#include "tim.h"
#include "usart.h"
#include "../inc/bsp_plate.h"


int plate[3] = {60, 150, 245};

// 串口1收到的字节：0x67 = 抓取完成，0x68 = 放置完成
static uint8_t plateData[1] = {0};

volatile uint8_t armDone = 0;   // 0=等待中，0x67=抓取完成，0x68=放置完成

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

// 告诉机械臂：我到位了，可以抓
void Plate_SendGrabReady(void)
{
    uint8_t cmd = 0xAA;

    armDone = 0;    // 先清掉上一次的完成标志
    HAL_UART_Transmit(&huart1, &cmd, 1, 100);
}

// 告诉机械臂：我到位了，可以放
void Plate_SendPlaceReady(void)
{
    uint8_t cmd = 0xBB;

    armDone = 0;
    HAL_UART_Transmit(&huart1, &cmd, 1, 100);
}

// 等机械臂完成，返回 0x67 或 0x68，超时返回 0
uint8_t Plate_WaitDone(uint16_t timeout_ms)
{
    uint32_t t0 = HAL_GetTick();

    while (HAL_GetTick() - t0 < timeout_ms) {
        if (armDone != 0) {
            return armDone;
        }

        // 保险：万一接收因为溢出停了，这里重新打开
        HAL_UART_Receive_IT(&huart1, plateData, 1);

        HAL_Delay(10);
    }

    return 0;
}

// 串口出错（溢出等）后要重新开接收，不然会一直收不到
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
        __HAL_UART_CLEAR_OREFLAG(huart);
        HAL_UART_Receive_IT(&huart1, plateData, 1);
    }
}

void Plate_Receive(void)
{
    if (plateData[0] == 0x67 || plateData[0] == 0x68) {
        armDone = plateData[0];
    }

    HAL_UART_Receive_IT(&huart1, plateData, 1);
}
