/**
  ******************************************************************************
  * @file    app_line_tracking.c
  * @brief   五路循迹：权重误差 + 差速 P 控制 + 丢线找线
  *          ---------------------------------------------------------------
  *          Read_Tracking() 返回 5 位，bit0 = OUT1(最左) … bit4 = OUT5(最右)，
  *          **0 = 压黑线，1 = 白底**。
  *
  *          三个要点：
  *            1) 5 路开关量加权平均成连续偏差 e（-200 ~ +200，0 = 正中）；
  *            2) P 控制：转向量 = KP × e，限幅后做左右差速；
  *            3) 丢线分三段处理（窄胶带、两个探头之间必然有盲区）：
  *                 0 ~ KEEP_MS      ：按上次动作继续走，多半马上又能压到线
  *                 KEEP_MS ~ SEEK_MS：边小幅前进边朝上次偏差方向扫线
  *                 超过 SEEK_MS     ：判定真丢线，停车
  *
  *          方向约定：e > 0 表示线在车的右侧 -> 需要右转（左轮快、右轮慢）。
  ******************************************************************************
  */

#include "../inc/app_line_tracking.h"
#include "../inc/app_motor.h"
#include "../../Core/Inc/main.h"        /* HAL_GetTick() */

/* ==================== 循迹参数（先在这里调） ==================== */
#define TRACK_KP              0.30f  /* 比例系数：转向量 = KP × 误差；振荡就减小，回线慢就加大 */
#define TRACK_TURN_LIMIT      0.80f  /* 转向量上限 = 基速 × 该比例（< 1 保证内侧轮不反转） */
#define TRACK_DEAD_ZONE       15     /* 误差死区（±），避免压线正中时来回抽搐 */

#define TRACK_LOST_KEEP_MS    1000    /* 丢线后先“按上次动作继续走”这么久 */
#define TRACK_LOST_SEEK_MS    1200   /* 之后转为扫线，累计超过这个时间就停车 */
#define TRACK_SEEK_BASE       25     /* 扫线时的前进分量（%） */
#define TRACK_SEEK_TURN       45     /* 扫线时的转向分量（%） */

/* ====================== 直角转弯参数 ====================== */
/* 总开关：改 0 就完全关掉直角逻辑，主循迹行为不受影响 */
#define TRACK_RA_ENABLE       1

/* 触发条件：左侧三路（OUT1 / OUT2 / OUT3）全部压黑线，且右侧两路不是全黑。
 * 旋转方向固定为“左转”（原地逆时针）。
 * 退出条件：只剩中间 OUT3 一路压线（0b11011），也就是车头已经对准新的直线。 */
#define TRACK_RA_CONFIRM      2      /* 连续几次采样确认触发（5ms 一次，2 次 = 10ms） */
#define TRACK_RA_TURN_POWER   40     /* 原地旋转力度（%） */
#define TRACK_RA_DONE_PAT     0x1Bu  /* 0b11011：只有中间探头压线 */
#define TRACK_RA_TIMEOUT_MS   1500   /* 旋转超时保护，超时就交回正常循迹 */
/* ========================================================= */

/* 探头权重：OUT1 最左 = -2 … OUT5 最右 = +2（只看物理位置，与电机编号无关） */
static const int8_t s_track_weight[5] = {-2, -1, 0, 1, 2};

static int16_t  s_last_turn = 0;      /* 上一拍的转向量，丢线时沿用 */
static uint32_t s_lost_tick = 0;      /* 丢线起始时刻 */
static uint8_t  s_is_lost   = 0;      /* 当前是否处于丢线状态 */

static uint8_t  s_ra_turning = 0;     /* 1 = 正在做直角旋转 */
static uint8_t  s_ra_cnt     = 0;     /* 直角触发确认计数 */
static uint32_t s_ra_tick    = 0;     /* 旋转开始时刻 */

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
    uint8_t  s   = Read_Tracking();
    uint32_t now = HAL_GetTick();

#if (TRACK_RA_ENABLE)
    /* ================= 直角转弯：正在旋转 ================= */
    if (s_ra_turning != 0U)
    {
        /* 只剩中间探头压线 -> 车头已经对准新的直线，交回正常循迹 */
        if ((s == TRACK_RA_DONE_PAT) || ((now - s_ra_tick) >= (uint32_t)TRACK_RA_TIMEOUT_MS))
        {
            s_ra_turning = 0U;
            s_ra_cnt     = 0U;
            s_last_turn  = 0;
            return;                 /* 下一拍进入正常循迹 */
        }

        Car_SetDiffSpeed(0, (int16_t)(-TRACK_RA_TURN_POWER));   /* 原地左转 */
        return;
    }

    /* ================= 直角转弯：检测触发 ================= */
    /* 左侧三路（OUT1~OUT3）全黑，且右侧两路不是全黑 */
    if (((s & 0x07U) == 0x00U) && ((s & 0x18U) != 0x00U))
    {
        if (s_ra_cnt < 250U)
        {
            s_ra_cnt++;
        }

        if (s_ra_cnt >= (uint8_t)TRACK_RA_CONFIRM)
        {
            s_ra_turning = 1U;
            s_ra_tick    = now;
            s_is_lost    = 0U;
            Car_SetDiffSpeed(0, (int16_t)(-TRACK_RA_TURN_POWER));
            return;
        }
    }
    else
    {
        s_ra_cnt = 0U;
    }
#endif

    uint8_t lost = 0U;
    int16_t err  = Track_CalcError(s, &lost);
    int16_t base;
    int16_t turn;

    if (lost != 0U)
    {
        /* ================= 丢线：继续走 -> 扫线 -> 停车 ================= */
        uint32_t lost_ms;

        if (s_is_lost == 0U)
        {
            s_is_lost   = 1U;
            s_lost_tick = HAL_GetTick();
        }

        lost_ms = HAL_GetTick() - s_lost_tick;

        if (lost_ms <= TRACK_LOST_KEEP_MS)
        {
            /* 第一段：刚丢线，先按上一拍的动作继续走。
             * 窄胶带夹在两个探头之间时，走几步就会重新压到线。 */
            base = (int16_t)((int32_t)Car_GetSpeed() * 8 / 10);
            turn = s_last_turn;
        }
        else if (lost_ms <= TRACK_LOST_SEEK_MS)
        {
            /* 第二段：还没找到，边小幅前进边朝上次偏差方向扫线。
             * 上次转向为正（线在右）就继续往右扫，否则往左；都为零就默认往右扫。 */
            int16_t dir = (s_last_turn < 0) ? (int16_t)-1 : (int16_t)1;

            base = TRACK_SEEK_BASE;
            turn = (int16_t)(dir * TRACK_SEEK_TURN);
        }
        else
        {
            /* 第三段：确认是真丢线（冲出赛道），停车 */
            s_last_turn = 0;
            Car_Stop();
            return;
        }
    }
    else
    {
        /* ================= 正常循线：P 控制 ================= */
        float f_turn;
        float limit;

        s_is_lost = 0U;
        base      = (int16_t)Car_GetSpeed();

        /* 死区：正中间压线时不要来回修正 */
        if (err > -TRACK_DEAD_ZONE && err < TRACK_DEAD_ZONE)
        {
            err = 0;
        }

        f_turn = TRACK_KP * (float)err;
        limit  = TRACK_TURN_LIMIT * (float)base;

        if (f_turn >  limit) f_turn =  limit;
        if (f_turn < -limit) f_turn = -limit;

        turn        = (int16_t)f_turn;
        s_last_turn = turn;
    }

    /* turn > 0 = 右转（左轮快、右轮慢） */
    Car_SetDiffSpeed(base, turn);
}
