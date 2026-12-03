/**
  ******************************************************************************
  * @file    app_motor.c
  * @brief   应用层实现：麦克纳姆轮小车的前进 / 后退 / 左转 / 右转 / 停车
  ******************************************************************************
  */

#include "../inc/app_motor.h"
#include "../../bsp/inc/bsp_motor.h"
#include "../inc/motor_speed.h"        // total_distance, MotorSpeed_UpdateAll
#include "../../bsp/inc/Serial.h"       // VisionFrame, Vision_GetLatest
#include "../../Core/Inc/main.h"        // HAL_GetTick()

/* 当前默认行驶速度（1 ~ 100）。左转/右转用同一个值，保证转弯和直行速度一致 */
static int16_t s_car_speed = CAR_SPEED_DEFAULT;

/**
  * @brief  速度限幅到 -100 ~ +100。
  */
static int16_t Car_LimitSpeed(int16_t speed)
{
    if (speed > MOTOR_SPEED_MAX)
    {
        return MOTOR_SPEED_MAX;
    }
    if (speed < MOTOR_SPEED_MIN)
    {
        return MOTOR_SPEED_MIN;
    }

    return speed;
}

void Car_Init(void)
{
    s_car_speed = CAR_SPEED_DEFAULT;
    Motor_Init();
}

void Car_SetSpeed(uint8_t percent)
{
    if (percent > (uint8_t)MOTOR_SPEED_MAX)
    {
        percent = (uint8_t)MOTOR_SPEED_MAX;
    }

    s_car_speed = (int16_t)percent;
}

uint8_t Car_GetSpeed(void)
{
    return (uint8_t)s_car_speed;
}

void Car_SetWheelSpeed(int16_t lf, int16_t rf, int16_t lb, int16_t rb)
{
    Motor_SetSpeed(MOTOR_LF, Car_LimitSpeed(lf));
    Motor_SetSpeed(MOTOR_RF, Car_LimitSpeed(rf));
    Motor_SetSpeed(MOTOR_LB, Car_LimitSpeed(lb));
    Motor_SetSpeed(MOTOR_RB, Car_LimitSpeed(rb));
}

void Car_SetDiffSpeed(int16_t base_fwd, int16_t turn)
{
    /* 物理前进方向上的左右轮目标：turn > 0 时左轮快、右轮慢 -> 车头向右 */
    int16_t left  = (int16_t)(base_fwd + turn);
    int16_t right = (int16_t)(base_fwd - turn);

    /* 整车极性（CAR_LONGITUDINAL_REVERSED）对左右轮乘同一个符号，不影响转向关系 */
    int16_t sign = (CAR_LONGITUDINAL_REVERSED != 0) ? (int16_t)-1 : (int16_t)1;
    left  = (int16_t)(left  * sign);
    right = (int16_t)(right * sign);

    /* 等比缩放：一侧超上限时整体缩小，避免“单轮限幅”把车突然拐出去 */
    int16_t mag_l = (left  < 0) ? (int16_t)(-left)  : left;
    int16_t mag_r = (right < 0) ? (int16_t)(-right) : right;
    int16_t mag   = (mag_l > mag_r) ? mag_l : mag_r;

    if (mag > MOTOR_SPEED_MAX)
    {
        left  = (int16_t)((int32_t)left  * MOTOR_SPEED_MAX / mag);
        right = (int16_t)((int32_t)right * MOTOR_SPEED_MAX / mag);
    }

    Car_SetWheelSpeed(left, right, left, right);
}

/**
  * @brief  直行时四个轮子应给的速度值（含方向标定）。
  *         按实测：正速度让轮子往车尾转时，CAR_LONGITUDINAL_REVERSED = 1，这里取负。
  */
static int16_t Car_ForwardSpeed(void)
{
    return (CAR_LONGITUDINAL_REVERSED != 0) ? (int16_t)(-s_car_speed) : s_car_speed;
}

void Car_Forward(void)
{
    int16_t speed = Car_ForwardSpeed();

    /* 四轮同向 -> 整车沿车头方向直行 */
    Car_SetWheelSpeed(speed, speed, speed, speed);
}

void Car_Backward(void)
{
    int16_t speed = (int16_t)(-Car_ForwardSpeed());

    /* 四轮同向但与前进相反 -> 整车倒退 */
    Car_SetWheelSpeed(speed, speed, speed, speed);
}

void Car_TurnLeft(void)
{
    int16_t speed = s_car_speed;

    /* 左侧后退 + 右侧前进 -> 绕车体中心逆时针自转（车头向左摆） */
    Car_SetWheelSpeed((int16_t)(-speed), speed,
                      (int16_t)(-speed), speed);
}

void Car_TurnRight(void)
{
    int16_t speed = s_car_speed;

    /* 左侧前进 + 右侧后退 -> 绕车体中心顺时针自转（车头向右摆） */
    Car_SetWheelSpeed(speed, (int16_t)(-speed),
                      speed, (int16_t)(-speed));
}

void Car_Stop(void)
{
    Motor_StopAll();
}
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

    Car_SetDiffSpeed((int16_t)speed, 0);  // 直行

    while ((Car_GetMileage() - start) < target) {
        MotorSpeed_UpdateAll();           // 边走边更新里程
        if (HAL_GetTick() - t0 > 5000) {  // 5秒还没走到就放弃
            Car_Stop();
            return 0;
        }
        HAL_Delay(1);
    }

    Car_Stop();
    return 1;
}

/* ==================== 横移与视觉对位 ==================== */

void Car_Strafe(int16_t v)                // v > 0 向右
{
    Car_SetWheelSpeed((int16_t)(-v), v, v, (int16_t)(-v));
}

uint8_t Vision_Align(int8_t tol_mm, uint16_t timeout_ms)
{
    uint32_t t0 = HAL_GetTick();

    while (HAL_GetTick() - t0 < timeout_ms) {
        VISIONFRAME *f = Vision_GetLatest();

        if (f == 0) {  // 目标丢了
            Car_Stop();
            return 0;
        }

        int8_t off = f->offset_mm;

        if (off > -tol_mm && off < tol_mm) {   // 已经在中间
            Car_Stop();
            return 1;
        }

        if (off > 0) Car_Strafe(30);           // 目标在右 -> 往右移
        else         Car_Strafe(-30);

        HAL_Delay(60);                         // 走一小步
        Car_Stop();
        HAL_Delay(50);                         // 停稳，等视觉刷新
    }

    Car_Stop();
    return 0;
}