//
// Created by 15594 on 2026/12/16.
//
#include "../inc/app_mileage.h"
#include "../inc/app_motor.h"
#include "../../bsp/inc/bsp_encoder.h"   // total_distance, MotorSpeed_UpdateAll
#include "../../Core/Inc/main.h"         // HAL_GetTick, HAL_Delay

/* ==================== 里程与定距 ==================== */

float Car_GetMileage(void)
{
    return (total_distance[0] + total_distance[1]
          + total_distance[2] + total_distance[3]) / 4.0f;
}

uint8_t Car_GoDistance(float mm, uint8_t speed)
{
    float start  = Car_GetMileage();
    float target = mm / 1000.0f;          // 毫米换成米
    uint32_t t0  = HAL_GetTick();

    if (target >= 0) {
        Car_SetDiffSpeed((int16_t)speed, 0);        // 往前走
    } else {
        Car_SetDiffSpeed((int16_t)(-speed), 0);     // 往后走
    }

    while (1) {
        float gone = Car_GetMileage() - start;

        MotorSpeed_UpdateAll();           // 边走边更新里程

        if (target >= 0 && gone >= target) break;   // 往前走：走够了
        if (target <  0 && gone <= target) break;   // 往后走：退够了

        if (HAL_GetTick() - t0 > 5000) {  // 5秒还没走到就放弃
            Car_Stop();
            return 0;
        }
        HAL_Delay(1);
    }

    Car_Stop();
    return 1;
}
