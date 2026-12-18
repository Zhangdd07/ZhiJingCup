//
// Created by 15594 on 2026/12/1.
//

#ifndef COMPETATION_BSP_VISION_H
#define COMPETATION_BSP_VISION_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

typedef struct {
    uint8_t type;     //帧类型
    uint8_t d0;       //0x01:颜色1  0x02/0x03:dx(mm,int8)  0x04:距离cm  0x06:左右
    uint8_t d1;       //0x01:颜色2  0x02/0x03:dy(mm,int8)  0x04:横向(mm,int8)
    uint8_t d2;       //0x01:颜色3  0x02:颜色  0x03:环号  0x04:方块颜色
    uint8_t d3;       //固定0
    uint32_t tick;    //收帧时刻
    uint8_t valid;    //1有效0无效
}VISIONFRAME;

extern VISIONFRAME visionFrame;
extern uint8_t receiveData[10];
int _write(int file, char *ptr, int len);
extern volatile uint8_t grabOrder[3];
extern volatile uint8_t orderReady;      // 1 = 已经收到扫码结果

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart);

VISIONFRAME* Vision_GetLatest();

#endif //COMPETATION_BSP_VISION_H
