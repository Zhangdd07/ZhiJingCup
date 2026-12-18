//
// Created by 15594 on 2026/12/16.
//

#ifndef COMPETATION_APP_PLACE_H
#define COMPETATION_APP_PLACE_H

#include <stdint.h>

/**
  * @brief  C区放置流程：找 i 号圆环 -> 对准 -> 转盘 -> 发 0xBB -> 等 0x68，共 3 次。
  * @retval 1 放完 3 个  0 中途失败
  */
uint8_t Task_PlaceC(void);

#endif //COMPETATION_APP_PLACE_H
