/**
  ******************************************************************************
  * @file    bsp_line_tracking.h
  * @brief   五路循迹模块（TCRT5000 类数字量输出）的读取
  *          ---------------------------------------------------------------
  *          模块 OUT1 ~ OUT5 与单片机引脚的对应关系：
  *
  *            bit0 = OUT1 = PB5     最左
  *            bit1 = OUT2 = PB4
  *            bit2 = OUT3 = PB3     中间
  *            bit3 = OUT4 = PA15    ← 注意在 GPIOA，不是 PB15
  *            bit4 = OUT5 = PB12    最右
  *
  *          电平定义：**压到黑线 = 低电平 = 0**，白底 = 高电平 = 1。
  *          所以 Read_Tracking() 返回 0b11011 表示只有中间探头压线。
  ******************************************************************************
  */

#ifndef COMPETATION_BSP_LINE_TRACKING_H
#define COMPETATION_BSP_LINE_TRACKING_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define TRACK_BLACK   0u   /**< 探头压到黑线时的电平 */
#define TRACK_WHITE   1u   /**< 探头在白底上的电平 */

/**
  * @brief  读一次五路探头的组合状态。
  * @retval bit0~bit4 分别对应 OUT1~OUT5；某位为 0 表示该探头压在黑线上。
  */
uint8_t Read_Tracking(void);

#ifdef __cplusplus
}
#endif

#endif /* COMPETATION_BSP_LINE_TRACKING_H */
