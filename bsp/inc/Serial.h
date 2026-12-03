//
// Created by 15594 on 2026/12/1.
//

#ifndef COMPETATION_SERIAL_H
#define COMPETATION_SERIAL_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

typedef struct {
    uint8_t type; //帧类型
    uint8_t dist_cm;  //距离
    int8_t offset_mm; //横向位移
    uint8_t data2; //数据2
    uint8_t data3; //数据3
    uint32_t tick; //收帧时刻
    uint8_t valid; //1有效0无效

}VISIONFRAME;

extern VISIONFRAME visionFrame;
extern uint8_t receiveData[10];
int _write(int file, char *ptr, int len);
extern uint8_t grabOrder[3];
extern uint8_t orderReady;      // 1 = 已经收到扫码结果

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart);

VISIONFRAME* Vision_GetLatest();

#endif //COMPETATION_SERIAL_H
