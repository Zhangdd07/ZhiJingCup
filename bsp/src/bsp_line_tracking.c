//
// Created by 15594 on 2026/11/13.
//

#include "../inc/bsp_line_tracking.h"
#include "../../Core/Inc/main.h"     // OUT1~OUT5 的宏

volatile uint8_t g_trackRaw = 0;     // 调试用：最近一次读到的原始电平

uint8_t Read_Tracking(void) {
    uint8_t val = 0;
    val |= HAL_GPIO_ReadPin(OUT1_GPIO_Port, OUT1_Pin) << 0; // 最左
    val |= HAL_GPIO_ReadPin(OUT2_GPIO_Port, OUT2_Pin) << 1;
    val |= HAL_GPIO_ReadPin(OUT3_GPIO_Port, OUT3_Pin) << 2; // 中间
    val |= HAL_GPIO_ReadPin(OUT4_GPIO_Port, OUT4_Pin) << 3;
    val |= HAL_GPIO_ReadPin(OUT5_GPIO_Port, OUT5_Pin) << 4; // 最右
    g_trackRaw = val;
    return val;     // 1 = 压黑线
}
