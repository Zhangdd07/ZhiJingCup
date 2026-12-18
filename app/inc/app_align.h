//
// Created by 15594 on 2026/12/13.
//

#ifndef COMPETATION_APP_ALIGN_H
#define COMPETATION_APP_ALIGN_H

#include <stdint.h>

/**
  * @brief  等一帧指定类型的目标。
  * @param  t          帧类型（0x02 物料 / 0x03 圆环）
  * @param  match      d2 要等于多少（0xFF = 不挑）
  * @param  timeout_ms 超时（ms）
  * @retval 1 等到了  0 超时
  */
uint8_t Vision_Wait(uint8_t t, uint8_t match, uint16_t timeout_ms);

/**
  * @brief  视觉对准：一点一点把物料挪到夹爪下面。
  * @param  t          帧类型
  * @param  match      d2 要等于多少（0xFF = 不挑）
  * @param  tol_mm     允许误差（mm）
  * @param  timeout_ms 超时（ms）
  * @retval 1 对准  0 失败
  */
uint8_t Vision_AlignTo(uint8_t t, uint8_t match, int8_t tol_mm, uint16_t timeout_ms);

/**
  * @brief  对准当前看到的物料（不挑颜色）。
  * @param  tol_mm     允许误差（mm）
  * @param  timeout_ms 超时（ms）
  * @retval 1 对准  0 失败
  */
uint8_t Vision_Align(int8_t tol_mm, uint16_t timeout_ms);

#endif //COMPETATION_APP_ALIGN_H
