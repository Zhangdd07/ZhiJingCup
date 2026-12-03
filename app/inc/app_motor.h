/**
  ******************************************************************************
  * @file    app_motor.h
  * @brief   应用层：麦克纳姆轮小车底盘的整车运动控制
  *          ---------------------------------------------------------------
  *          轮子编号（俯视，车头朝上）：
  *
  *                         车头
  *                LF(左前)        RF(右前)
  *                LB(左后)        RB(右后)
  *
  *          运动定义：
  *            前进     四个轮子同向转动，方向由 CAR_LONGITUDINAL_REVERSED 标定
  *            后退     与前进相反
  *            左转     原地逆时针自转：左前/左后反转，右前/右后正转
  *            右转     原地顺时针自转：左前/左后正转，右前/右后反转
  *
  *          所有函数都是“设置目标状态”，调用后立即返回、不阻塞，
  *          需要持续多久由调用者用 HAL_Delay() 或自己写的状态机控制。
  ******************************************************************************
  */

#ifndef COMPETATION_APP_MOTOR_H
#define COMPETATION_APP_MOTOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* ============================ 用户配置区 ============================ */

/* 默认行驶速度（1 ~ 100，占空比百分比）
 * 循迹阶段 60~70 比较好跑：再快五路探头来不及修正，再慢过弯会掉线。 */
#define CAR_SPEED_DEFAULT   65

/* 直行方向标定（★ 现在保持 0）：
 *   0 = Car_Forward() 用正速度。因为 bsp_motor.h 的四个 MOTOR_xx_INVERT 已经
 *       把整车极性补齐成“正速度 = 物理前进”，这里不需要再翻。
 *   1 = 只翻“前进/后退”，会让左右转与前进相反（之前的坑，别再用了）。
 *
 * 历史教训：整体极性反相时，用这个宏翻前进/后退，左右转也会跟着反，
 * 表现为“前进对了、左转变右转”。正确做法是改 bsp 的四个 INVERT。 */
#define CAR_LONGITUDINAL_REVERSED   0

/* =================================================================== */

/**
  * @brief  小车底盘初始化（内部会调用 Motor_Init 启动 PWM）。
  * @note   需在 MX_GPIO_Init() / MX_TIM3_Init() / MX_TIM4_Init() 之后调用。
  */
void Car_Init(void);

/**
  * @brief  设置默认行驶速度，之后前进/后退/左转/右转都用这个速度。
  * @param  percent 1 ~ 100（超过 100 按 100 处理）
  */
void Car_SetSpeed(uint8_t percent);

/**
  * @brief  读取当前默认行驶速度（1 ~ 100）。
  */
uint8_t Car_GetSpeed(void);

/**
  * @brief  前进：四个轮子同向转动，车头方向。
  * @note   具体用正速度还是负速度由 CAR_LONGITUDINAL_REVERSED 标定。
  */
void Car_Forward(void);

/**
  * @brief  后退：与前进相反。
  */
void Car_Backward(void);

/**
  * @brief  左转（原地逆时针自转）：左侧两轮反转，右侧两轮正转。
  */
void Car_TurnLeft(void);

/**
  * @brief  右转（原地顺时针自转）：左侧两轮正转，右侧两轮反转。
  */
void Car_TurnRight(void);

/**
  * @brief  停车：四个轮子全部断电自由滑行。
  */
void Car_Stop(void);

/**
  * @brief  按轮子分别给定速度，用于后续扩展平移、PID 差速等玩法。
  * @param  lf 左前轮速度 -100 ~ +100
  * @param  rf 右前轮速度 -100 ~ +100
  * @param  lb 左后轮速度 -100 ~ +100
  * @param  rb 右后轮速度 -100 ~ +100
  */
void Car_SetWheelSpeed(int16_t lf, int16_t rf, int16_t lb, int16_t rb);

/**
  * @brief  差速行驶：以 base_fwd 的基速边走边转，供循迹 / PID 使用。
  * @param  base_fwd 物理前进方向上的基速，单位 %（1 ~ 100，传正数即可）
  * @param  turn     转向量（%）：> 0 向右转（左轮快、右轮慢），< 0 向左转
  * @note   内部自动处理两件事：
  *         1) CAR_LONGITUDINAL_REVERSED 造成的整体极性；
  *         2) 左右轮超出 ±100 时等比缩放，保证不破坏转向比例。
  */
void Car_SetDiffSpeed(int16_t base_fwd, int16_t turn);

/**
  * @brief  四个轮子的平均累计里程（米）。用于定距行驶。
  */
float Car_GetMileage(void);

/**
  * @brief  定距直行。
  * @param  mm     要走多少毫米
  * @param  speed  速度百分比 1~100
  * @retval 1 走到位  0 超时失败
  */
uint8_t Car_GoDistance(float mm, uint8_t speed);

/**
  * @brief  横移（麦轮专用）。
  * @param  v  > 0 向右移，< 0 向左移
  */
void Car_Strafe(int16_t v);

/**
  * @brief  视觉引导的横向对准：横移到目标落进车体中线。
  * @param  tol_mm      允许误差（mm），建议 5~10
  * @param  timeout_ms  超时（ms）
  * @retval 1 对准  0 失败
  */
uint8_t Vision_Align(int8_t tol_mm, uint16_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif /* COMPETATION_APP_MOTOR_H */
