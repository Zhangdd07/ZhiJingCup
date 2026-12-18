//
// Created by 15594 on 2026/12/13.
//

#ifndef COMPETATION_APP_RACE_H
#define COMPETATION_APP_RACE_H

#include <stdint.h>

/**
  * @brief  比赛主流程：扫码 -> 循迹 -> B区抓取 -> 循迹 -> C区放置 -> 停。
  * @note   放在主循环里反复调用，自己维护状态。
  */
void Race_Run(void);

/**
  * @brief  把流程复位到“等扫码”状态。
  */
void Race_Reset(void);

#endif //COMPETATION_APP_RACE_H
