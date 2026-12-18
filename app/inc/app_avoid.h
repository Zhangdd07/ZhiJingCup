//
// Created by 15594 on 2026/12/12.
//

#ifndef COMPETATION_APP_AVOID_H
#define COMPETATION_APP_AVOID_H

#include <stdint.h>

/**
  * @brief  A区绕行：看到方块 -> 按颜色决定左/右绕 -> 绕过去 -> 横移回线。
  * @retval 1 绕完一个  0 失败（还没走近 / 没颜色 / 超时）
  */
uint8_t Task_AvoidA(void);

void Avoid_Strafe(int16_t v);                              // 横移：v > 0 向右
void Avoid_Stop(void);                                     // 停车
void Avoid_StrafeToLine(int8_t dir, uint16_t timeout_ms);  // 横移找线：dir > 0 向右找

#endif //COMPETATION_APP_AVOID_H
