/**
  ******************************************************************************
  * @file    bsp_line_tracking.c
  * @brief   五路循迹模块读取（黑线 = 低电平）
  ******************************************************************************
  */

#include "../inc/bsp_line_tracking.h"
#include "../../Core/Inc/main.h"     /* OUT1~OUT5 的端口 / 引脚宏定义 */

uint8_t Read_Tracking(void)
{
    uint8_t val = 0U;

    /* 统一使用 main.h 里的 OUTx_GPIO_Port / OUTx_Pin 宏：
     * 这样即使以后改引脚，也不会出现“把 PA15 写成 PB15”这种端口错误。 */
    val |= (uint8_t)HAL_GPIO_ReadPin(OUT1_GPIO_Port, OUT1_Pin) << 0;   /* 最左 */
    val |= (uint8_t)HAL_GPIO_ReadPin(OUT2_GPIO_Port, OUT2_Pin) << 1;
    val |= (uint8_t)HAL_GPIO_ReadPin(OUT3_GPIO_Port, OUT3_Pin) << 2;   /* 中间 */
    val |= (uint8_t)HAL_GPIO_ReadPin(OUT4_GPIO_Port, OUT4_Pin) << 3;   /* PA15 */
    val |= (uint8_t)HAL_GPIO_ReadPin(OUT5_GPIO_Port, OUT5_Pin) << 4;   /* 最右 */

    return val;   /* 例如 0b11011 表示只有中间探头压线 */
}
