//
// Created by 15594 on 2026/12/1.
//

#ifndef COMPETATION_BSP_PLATE_H
#define COMPETATION_BSP_PLATE_H

#include <stdint.h>

/* 机械臂抓/放一次大约 35 秒，等它的超时设 40 秒 */
#define ARM_TIMEOUT_MS   40000U

extern int plate[3];
extern volatile uint8_t armDone;

void plateInit(void);
void TurnPlate(int num);
void Plate_Receive(void);

void Plate_SendGrabReady(void);              // 发 0xAA
void Plate_SendPlaceReady(void);             // 发 0xBB
uint8_t Plate_WaitDone(uint16_t timeout_ms); // 等 0x67 / 0x68

#endif //COMPETATION_BSP_PLATE_H
