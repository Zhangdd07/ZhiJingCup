//
// Created by 15594 on 2026/12/16.
//
#include "../inc/app_grab.h"
#include "../inc/app_align.h"            // Vision_AlignTo
#include "../inc/app_mileage.h"          // Car_GoDistance
#include "../../bsp/inc/bsp_plate.h"     // TurnPlate, Plate_SendGrabReady, Plate_WaitDone
#include "../../bsp/inc/bsp_vision.h"    // orderReady, grabOrder
#include "../../Core/Inc/main.h"

/* ==================== B区抓取流程 ==================== */

/* B区抓取要不要先用视觉对准：
 *   1 = 先用视觉把物料对准，再抓（需要视觉在发 0x02 帧）
 *   0 = 不对准，车停好、物料直接在夹爪下面，直接转盘 + 抓
 */
#define GRAB_NEED_ALIGN   1

/* 找不到物料时前后找的参数 */
#define GRAB_ALIGN_MS     3000      // 每次对位最多等多久
#define GRAB_STEP_MM      20        // 每次挪多少毫米
#define GRAB_FWD_MAX      100       // 向前最多挪 10cm
#define GRAB_BACK_MAX     200       // 向后最多挪 20cm
#define GRAB_SEARCH_MS    45000U    // 最多找多久（45秒）

// 全部抓完返回 1；机械臂失败返回 0（可以重试）；找不到物料也返回 1（交给主流程去C区）
uint8_t Task_GrabB(void)
{
    static uint8_t i = 1;           // 记住抓到第几个了，失败下次接着抓，不回到 1 号位
#if (GRAB_NEED_ALIGN == 1)
    uint8_t  color;
    uint16_t moved_fwd;             // 已经向前挪了多少毫米
    uint16_t moved_back;            // 已经向后挪了多少毫米
    uint32_t t0;
    uint8_t  ok;
#endif

    if (i > 3) {
        i = 1;                      // 上一轮已经全部抓完
    }

    for (; i <= 3; i++) {
#if (GRAB_NEED_ALIGN == 1)
        if (orderReady == 0) {          // 还没收到扫码结果
            return 0;
        }

        color = grabOrder[i - 1];                       // 第 i 个要抓的颜色

        // 对位：看不到就前后挪一挪，前 10cm、后 20cm 都挪完或超时 45 秒就放弃这一段
        moved_fwd  = 0;
        moved_back = 0;
        t0 = HAL_GetTick();
        ok = 0;

        while (1) {
            if (Vision_AlignTo(0x02, color, 6, GRAB_ALIGN_MS) == 1) {
                ok = 1;                 // 对准了
                break;
            }
            if (HAL_GetTick() - t0 > GRAB_SEARCH_MS) {      // 找了 45 秒
                break;
            }

            if (moved_fwd < GRAB_FWD_MAX) {
                Car_GoDistance(GRAB_STEP_MM, 40);           // 往前挪一小步
                moved_fwd += GRAB_STEP_MM;
            } else if (moved_back < GRAB_BACK_MAX) {
                Car_GoDistance(-GRAB_STEP_MM, 40);          // 往前找完了，往后找
                moved_back += GRAB_STEP_MM;
            } else {
                break;                  // 前 10cm、后 20cm 都走完了
            }

            HAL_Delay(200);
        }

        if (ok == 0) {                  // 找不到，B区到此为止，交给主流程去C区
            i = 1;
            return 1;
        }
#endif

        TurnPlate(i);                   // 转盘转到第 i 个槽位
        HAL_Delay(600);                 // 等舵机转到位

        Plate_SendGrabReady();          // 发 0xAA
        if (Plate_WaitDone(ARM_TIMEOUT_MS) != 0x67) {
            return 0;                   // 机械臂没回 0x67，i 停在原地
        }
    }

    i = 1;                              // 三个都抓完，下一轮从头开始
    return 1;
}
