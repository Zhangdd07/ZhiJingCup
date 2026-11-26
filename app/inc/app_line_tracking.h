/**
  ******************************************************************************
  * @file    app_line_tracking.h
  * @brief   五路循迹（权重误差 + 差速 P 控制）
  *          ---------------------------------------------------------------
  *          用法：主循环里周期调用（建议 5~10ms 一次）
  *
  *              while (1) {
  *                  Track_line();
  *                  HAL_Delay(5);
  *              }
  *
  *          参数（KP / 转向限幅 / 死区 / 丢线时间）都在 app_line_tracking.c
  *          顶部的宏里，调车时只改那一块。
  ******************************************************************************
  */

#ifndef COMPETATION_APP_LINE_TRACKING_H
#define COMPETATION_APP_LINE_TRACKING_H

#ifdef __cplusplus
extern "C" {
#endif

#include "../../bsp/inc/bsp_line_tracking.h"

/**
  * @brief  执行一拍循迹：读探头 -> 算偏差 -> 差速修正（不阻塞）。
  * @note   连续丢失黑线超过设定时间会自动停车。
  */
void Track_line(void);

#ifdef __cplusplus
}
#endif

#endif /* COMPETATION_APP_LINE_TRACKING_H */
