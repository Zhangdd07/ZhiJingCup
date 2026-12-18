//
// Created by 15594 on 2026/12/16.
//
#include "../inc/app_place.h"
#include "../inc/app_align.h"            // Vision_AlignTo
#include "../inc/app_mileage.h"          // Car_GoDistance
#include "../../bsp/inc/bsp_plate.h"     // TurnPlate, Plate_SendPlaceReady, Plate_WaitDone
#include "../../Core/Inc/main.h"

/* ==================== C区放置流程 ==================== */

/* C区放置要不要先用视觉对准：
 *   1 = 先对准圆环再放（需要视觉在发 0x03 帧）
 *   0 = 不对准，转盘转到对应槽位就放
 */
#define PLACE_NEED_ALIGN   1

/* 找不到圆环时前后找的参数（和 B 区一样） */
#define PLACE_ALIGN_MS    3000      // 每次对位最多等多久
#define PLACE_STEP_MM     20        // 每次挪多少毫米
#define PLACE_FWD_MAX     100       // 向前最多挪 10cm
#define PLACE_BACK_MAX    200       // 向后最多挪 20cm
#define PLACE_SEARCH_MS   45000U    // 最多找多久（45秒）

// 全部放完返回 1；机械臂失败返回 0（可以重试）；找不到圆环也返回 1（交给主流程继续循迹）
uint8_t Task_PlaceC(void)
{
    static uint8_t i = 1;           // 记住放到第几个了，失败下次接着放
#if (PLACE_NEED_ALIGN == 1)
    uint16_t moved_fwd;             // 已经向前挪了多少毫米
    uint16_t moved_back;            // 已经向后挪了多少毫米
    uint32_t t0;
    uint8_t  ok;
#endif

    if (i > 3) {
        i = 1;                      // 上一轮已经全部放完
    }

    for (; i <= 3; i++) {
#if (PLACE_NEED_ALIGN == 1)
        // 对位：看不到就前后挪一挪，前 10cm、后 20cm 都走完或超时 45 秒就放弃这一段
        moved_fwd  = 0;
        moved_back = 0;
        t0 = HAL_GetTick();
        ok = 0;

        while (1) {
            if (Vision_AlignTo(0x03, i, 6, PLACE_ALIGN_MS) == 1) {
                ok = 1;                 // 对准了
                break;
            }
            if (HAL_GetTick() - t0 > PLACE_SEARCH_MS) {     // 找了 45 秒
                break;
            }

            if (moved_fwd < PLACE_FWD_MAX) {
                Car_GoDistance(PLACE_STEP_MM, 40);          // 往前挪一小步
                moved_fwd += PLACE_STEP_MM;
            } else if (moved_back < PLACE_BACK_MAX) {
                Car_GoDistance(-PLACE_STEP_MM, 40);         // 往前找完了，往后找
                moved_back += PLACE_STEP_MM;
            } else {
                break;                  // 前 10cm、后 20cm 都走完了
            }

            HAL_Delay(200);
        }

        if (ok == 0) {                  // 找不到，C区到此为止，交给主流程继续循迹
            i = 1;
            return 1;
        }
#endif

        TurnPlate(i);                   // 第 i 个抓的物料在第 i 槽
        HAL_Delay(600);

        Plate_SendPlaceReady();         // 发 0xBB
        if (Plate_WaitDone(ARM_TIMEOUT_MS) != 0x68) {
            return 0;                   // 机械臂没回 0x68，i 停在原地
        }
    }

    i = 1;                              // 三个都放完，下一轮从头开始
    return 1;
}
