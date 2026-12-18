//
// Created by 15594 on 2026/12/16.
//

#ifndef COMPETATION_APP_MILEAGE_H
#define COMPETATION_APP_MILEAGE_H

#include <stdint.h>

/**
  * @brief  四个轮子的平均累计里程（米）。用于定距行驶。
  */
float Car_GetMileage(void);

/**
  * @brief  定距直行。
  * @param  mm     要走多少毫米
  * @param  speed  速度百分比 1~100
  * @retval 1 走到位  0 超时失败
  */
uint8_t Car_GoDistance(float mm, uint8_t speed);

#endif //COMPETATION_APP_MILEAGE_H
