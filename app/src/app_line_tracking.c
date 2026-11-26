/**
  ******************************************************************************
  * @file    app_line_tracking.c
  * @brief   五路循迹：权重误差 + 差速 P 控制（替代原来的模式表 + 原地自转）
  *          ---------------------------------------------------------------
  *          Read_Tracking() 返回 5 位，bit0 = OUT1(最左) … bit4 = OUT5(最右)，
  *          **0 = 压黑线，1 = 白底**。
  *
  *          思路：
  *            1) 把 5 路开关量加权平均成一个连续偏差 e（-200 ~ +200，0 = 正中）。
  *               多个探头同时压线时自动取平均，粗线、斜穿都不用单独列模式。
  *            2) P 控制：转向量 = KP × e，限幅后作为左右轮的差速。
  *            3) 全白（丢线）时沿用上一拍的转向量继续找线，超过设定时间就停车。
  *
  *          方向约定：e > 0 表示线在车的右侧 -> 需要右转（左轮快、右轮慢）。
  ******************************************************************************
  */

#include "../inc/app_line_tracking.h"
#include "../inc/app_motor.h"
#include "../../Core/Inc/main.h"        /* HAL_GetTick() */

/* ==================== 循迹参数（先在这里调） ==================== */
#define TRACK_KP             0.30f   /* 比例系数：转向量 = KP × 误差；振荡就减小，回线慢就加大 */
#define TRACK_TURN_LIMIT     0.80f   /* 转向量上限 = 基速 × 该比例（< 1 保证内侧轮不反转） */
#define TRACK_DEAD_ZONE      15      /* 误差死区（±），避免压线正中时来回抽搐 */
#define TRACK_LOST_HOLD_MS   300     /* 丢线后按上次方向继续找线的最长时间 */
#define TRACK_LOST_BASE      35      /* 找线时用的基速（%） */
/* =============================================================== */

/* 探头权重：OUT1 最左 = -2 … OUT5 最右 = +2（只看物理位置，与电机编号无关） */
static const int8_t s_track_weight[5] = {-2, -1, 0, 1, 2};

static int16_t  s_last_turn = 0;      /* 上一拍的转向量，丢线时沿用 */
static uint32_t s_lost_tick = 0;      /* 丢线起始时刻 */
static uint8_t  s_is_lost   = 0;      /* 当前是否处于丢线状态 */

/**
  * @brief  把 5 路电平换算成连续偏差。
  * @param  s     Read_Tracking() 的结果（0 = 黑线）
  * @param  lost  输出：1 = 一个探头都没压到线（全白）
  * @retval -200 ~ +200，正数表示线在车的右侧
  */
static int16_t Track_CalcError(uint8_t s, uint8_t *lost)
{
    int16_t sum = 0;
    uint8_t cnt = 0;
    uint8_t i;

    for (i = 0; i < 5U; i++)
    {
        if (((s >> i) & 0x01U) == 0U)      /* 0 = 压到黑线 */
        {
            sum += s_track_weight[i];
            cnt++;
        }
    }

    if (cnt == 0U)
    {
        *lost = 1U;
        return 0;
    }

    *lost = 0U;
    return (int16_t)((sum * 100) / (int16_t)cnt);
}

void Track_line(void)
{
    uint8_t s    = Read_Tracking();
    uint8_t lost = 0U;
    int16_t err  = Track_CalcError(s, &lost);
    int16_t base;

    if (lost != 0U)
    {
        /* ---------- 丢线（全白）：先按上次方向找线，撑不住就停车 ---------- */
        if (s_is_lost == 0U)
        {
            s_is_lost   = 1U;
            s_lost_tick = HAL_GetTick();
        }

        if ((HAL_GetTick() - s_lost_tick) > TRACK_LOST_HOLD_MS)
        {
            s_last_turn = 0;
            Car_Stop();
            return;
        }

        base = TRACK_LOST_BASE;
    }
    else
    {
        /* ---------- 正常循线：P 控制 ---------- */
        float turn;
        float limit;

        s_is_lost = 0U;
        base      = (int16_t)Car_GetSpeed();

        /* 死区：正中间压线时不要来回修正 */
        if (err > -TRACK_DEAD_ZONE && err < TRACK_DEAD_ZONE)
        {
            err = 0;
        }

        turn  = TRACK_KP * (float)err;
        limit = TRACK_TURN_LIMIT * (float)base;

        if (turn >  limit) turn =  limit;
        if (turn < -limit) turn = -limit;

        s_last_turn = (int16_t)turn;
    }

    /* turn > 0 = 右转（左轮快、右轮慢） */
    Car_SetDiffSpeed(base, s_last_turn);
}
