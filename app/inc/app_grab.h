//
// Created by 15594 on 2026/12/16.
//

#ifndef COMPETATION_APP_GRAB_H
#define COMPETATION_APP_GRAB_H

#include <stdint.h>

/**
  * @brief  B区抓取流程：按扫码颜色顺序对准 -> 转盘 -> 发 0xAA -> 等 0x67，共 3 次。
  * @retval 1 抓完 3 个  0 中途失败
  */
uint8_t Task_GrabB(void);

#endif //COMPETATION_APP_GRAB_H
