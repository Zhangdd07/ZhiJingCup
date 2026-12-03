//
// Created by 15594 on 2026/12/1.
//
/*【串口通信协议 v1.0】

硬件：OpenMV TX → STM32 PA10(RX)，OpenMV RX → STM32 PA9(TX)，GND共地。
参数：波特率115200，8数据位，1停止位，无校验。

帧格式（固定10字节）：
[0]0xAA [1]0x55 [2]类型 [3]数据0 [4]数据1 [5]数据2 [6]数据3 [7]校验 [8]0x0D [9]0x0A

校验 = (类型+数据0+数据1+数据2+数据3) & 0xFF

类型定义：
0x01 扫码完成：数据0~2=抓取顺序(1~3)，数据3=0
0x02 检测到物料：数据0=距离cm，数据1=横向偏移mm(int8)，数据2=颜色ID(1浅蓝2深蓝3绿)，数据3=序号
0x03 检测到圆环：数据0=距离cm，数据1=横向偏移mm(int8)，数据2=圆环编号，数据3=序号
0x04 检测到方块：数据0=距离cm，数据1=横向偏移mm(int8)，数据2=颜色(1红2黄)，数据3=0
0x05 无目标：全0

发送频率：检测到目标后连续发3帧相同内容，然后停止；无目标时每200ms发一帧0x05。
横向偏移定义：目标在图像中心右侧为正，左侧为负，单位mm。

与机械臂：其实最简单的方法是你接收到全部抓取放置顺序之后不发给我，自己底盘加转盘一起动到第一个指定位置，
停下不动后给我发一个0xAA让我执行抓取，我结束后给你发一个0x67表示抓取结束。然后你就移动到第二个
要抓取的位置（依旧底盘加转盘一起动），再次给我发0xAA，我抓完发送0x67……到了放置时你先移动到第一
个要放置的位置（依旧底盘转盘一起），停稳后给我发0xBB，我执行放置，放置完成后发0x68给你，你继续……直到结束*/

#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_uart.h"
#include "usart.h"
#include "../inc/Serial.h"
#include "../inc/plate.h"

int _write(int file, char *ptr, int len) //串口printf
{
    (void)file;
    HAL_UART_Transmit(&huart2, (uint8_t *)ptr, len, 100);
    return len;
}

uint8_t receiveData[10];
VISIONFRAME visionFrame;
uint8_t grabOrder[3] = {0,0,0};
uint8_t orderReady = 0;

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    //串口2：算法通信
    if(huart->Instance == USART2) {
        HAL_UART_Transmit_DMA(&huart2, receiveData, 10);
        if (receiveData[0] == 0xAA&&receiveData[1] == 0x55&&receiveData[8] == 0x0D&&receiveData[9] == 0x0A) {

            uint8_t sum = (uint8_t)(receiveData[2] + receiveData[3] + receiveData[4]
                                  + receiveData[5] + receiveData[6]) & 0xFF;

            if (sum == receiveData[7]) {          // 校验
                visionFrame.type      = receiveData[2];
                visionFrame.dist_cm   = receiveData[3];
                visionFrame.offset_mm = (int8_t)receiveData[4];
                visionFrame.data2     = receiveData[5];
                visionFrame.data3     = receiveData[6];
                visionFrame.tick      = HAL_GetTick();
                visionFrame.valid     = 1;
                if (receiveData[2] == 0x01) {
                    if (receiveData[3]>=1&&receiveData[3]<=3&&receiveData[4]>=1&&receiveData[4]<=3&&receiveData[5]>=1&&receiveData[5]<=3) {
                        grabOrder[0] = receiveData[3];
                        grabOrder[1] = receiveData[4];
                        grabOrder[2] = receiveData[5];
                        orderReady = 1;
                    }
                }
            }

            switch (visionFrame.type) {
                case 0x01: break;
            }
        }
        HAL_UART_Receive_DMA(&huart2, receiveData, 10);
    }
    // 串口1：机械臂通信
    else if(huart->Instance == USART1) {
        Plate_Receive();
    }
}

VISIONFRAME* Vision_GetLatest(void) {
    if (visionFrame.valid == 0) return 0;
    if (HAL_GetTick()-visionFrame.tick > 200) return 0;
    return &visionFrame;
}