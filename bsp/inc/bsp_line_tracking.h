//
// Created by 15594 on 2026/11/13.
//

#ifndef COMPETATION_BSP_LINE_TRACKING_H
#define COMPETATION_BSP_LINE_TRACKING_H
#include <stdint.h>
#include "stm32f1xx_hal.h"

// bit0=OUT1(PB5) 最左, bit1=OUT2(PB4), bit2=OUT3(PB3) 中间, bit3=OUT4(PA15), bit4=OUT5(PB12) 最右
// 1 = 压黑线
extern volatile uint8_t g_trackRaw;

uint8_t Read_Tracking(void);

#endif //COMPETATION_BSP_LINE_TRACKING_H
