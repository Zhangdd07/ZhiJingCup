//
// Created by 15594 on 2026/12/13.
//
#include "../inc/app_align.h"
#include "../inc/app_motor.h"
#include "../inc/app_mileage.h"         // Car_GoDistance
#include "../../bsp/inc/bsp_vision.h"      // VISIONFRAME, Vision_GetLatest
#include "../../Core/Inc/main.h"       // HAL_GetTick, HAL_Delay

/* ==================== 视觉坐标标定（实测） ====================
 * 物料放在三个位置量的：
 *   A 夹爪正下方        ：d0 = 15,  d1 = 37
 *   B 沿循迹方向 +35mm  ：d0 = 33(+18), d1 = 33
 *   C 沿车身右手边 +35mm：d0 = -3,  d1 = 24(-13)
 *
 * 相机和底盘差 90°，所以：
 *   视野的横向 d0  ->  底盘的前后
 *   视野的纵向 d1  ->  底盘的左右
 * ============================================================ */
#define VIEW_X_ZERO   15        // d0 的零点（物料在夹爪正下方时）
#define VIEW_Y_ZERO   35        // d1 的零点（物料在夹爪正下方时）
#define VIEW_X_MM     1.94f     // d0 每 1 个单位 = 多少毫米
#define VIEW_Y_MM     -2.69f     // d1 每 1 个单位 = 多少毫米

/* 每一步挪多大（嫌快就改小，嫌慢就改大） */
#define ALIGN_STEP_MM    5      // 前后一步最多走 5mm
#define ALIGN_STRAFE_V   40     // 横移速度 %
#define ALIGN_STEP_MS    20     // 横移一步持续多少毫秒
#define ALIGN_GO_V       40     // 前后速度 %

// 等一帧：类型 t、d2 == match（match 传 0xFF 表示不挑），超时返回 0
uint8_t Vision_Wait(uint8_t t, uint8_t match, uint16_t timeout_ms)
{
    uint32_t t0 = HAL_GetTick();

    while (HAL_GetTick() - t0 < timeout_ms) {
        VISIONFRAME *f = Vision_GetLatest();

        if (f != 0 && f->type == t) {
            if (match == 0xFF || f->d2 == match) {
                return 1;
            }
        }
        HAL_Delay(10);
    }

    return 0;
}

/* 对准：只认 t/match 的帧，把前后、左右都调进 ±tol
 *
 * 方向对应（基准：前 = 五路循迹方向）：
 *   物料偏右 -> 底盘前进      物料偏左 -> 底盘后退
 *   物料偏前 -> 底盘左移      物料偏后 -> 底盘右移
 */
uint8_t Vision_AlignTo(uint8_t t, uint8_t match, int8_t tol_mm, uint16_t timeout_ms)
{
    uint32_t t0 = HAL_GetTick();
    int16_t err_x, err_y;           // 视野偏差（单位：视觉读数）
    int16_t go, strafe;             // 换算成毫米：正 go = 前进，正 strafe = 右移
    int16_t step;

    while (HAL_GetTick() - t0 < timeout_ms) {
        VISIONFRAME *f = Vision_GetLatest();

        if (f == 0 || f->type != t) {
            HAL_Delay(10);              // 不是要的类型，等下一帧
            continue;
        }
        if (match != 0xFF && f->d2 != match) {
            HAL_Delay(10);              // 不是要的颜色/环号，等下一帧
            continue;
        }

        err_x = (int16_t)((int8_t)f->d0 - VIEW_X_ZERO);   // 正 = 物料在视野里偏右
        err_y = (int16_t)((int8_t)f->d1 - VIEW_Y_ZERO);   // 正 = 物料在视野里偏前

        go     = (int16_t)(err_x * VIEW_X_MM);            // 偏右 -> 前进（正数）
        strafe = (int16_t)(-err_y * VIEW_Y_MM);           // 偏前 -> 左移（负数）

        if (go > -tol_mm && go < tol_mm && strafe > -tol_mm && strafe < tol_mm) {
            Car_Stop();
            return 1;                   // 前后、左右都对准了
        }

        // 前后：一次最多走 ALIGN_STEP_MM 毫米
        if (go > tol_mm || go < -tol_mm) {
            step = go;
            if (step >  ALIGN_STEP_MM) step =  ALIGN_STEP_MM;
            if (step < -ALIGN_STEP_MM) step = -ALIGN_STEP_MM;
            Car_GoDistance((float)step, ALIGN_GO_V);
        }

        // 左右：走一小步就停，等下一帧
        if (strafe > tol_mm)       Car_Strafe(ALIGN_STRAFE_V);
        else if (strafe < -tol_mm) Car_Strafe(-ALIGN_STRAFE_V);

        HAL_Delay(ALIGN_STEP_MS);
        Car_Stop();
        HAL_Delay(20);
    }

    Car_Stop();
    return 0;
}

// 对准当前看到的物料，不挑颜色
uint8_t Vision_Align(int8_t tol_mm, uint16_t timeout_ms)
{
    return Vision_AlignTo(0x02, 0xFF, tol_mm, timeout_ms);
}
