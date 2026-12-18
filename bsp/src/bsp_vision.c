//
// Created by 15594 on 2026/12/1.
//
/*【串口通信协议 v1.0】

硬件：OpenMV TX → STM32 PA3(RX)，OpenMV RX → STM32 PA2(TX)，GND共地。
参数：波特率115200，8数据位，1停止位，无校验。

帧格式（固定10字节）：
[0]0xAA [1]0x55 [2]类型 [3]数据0 [4]数据1 [5]数据2 [6]数据3 [7]校验 [8]0x0D [9]0x0A

校验 = (类型+数据0+数据1+数据2+数据3) & 0xFF

类型定义：
0x01 扫码完成：数据0~2=抓取顺序(1~3)，数据3=0
0x02 检测到物料：数据0=距离cm，数据1=横向偏移mm(int8)，数据2=颜色ID(1浅蓝2深蓝3绿)，数据3=序号（此颜色物料所对应的顺序）
0x03 检测到圆环：数据0=距离cm，数据1=横向偏移mm(int8)，数据2=圆环编号，数据3=此圆环应放入的物料颜色
0x04 检测到方块：数据0=距离cm，数据1=横向偏移mm(int8)，数据2=颜色(1红2黄)，数据3=0
0x05 无目标：全0

发送频率：发送频率：每100ms持续发送数据。
横向偏移定义：目标在图像中心右侧为正，左侧为负，单位mm。

与机械臂：其实最简单的方法是你接收到全部抓取放置顺序之后不发给我，自己底盘加转盘一起动到第一个指定位置，
停下不动后给我发一个0xAA让我执行抓取，我结束后给你发一个0x67表示抓取结束。然后你就移动到第二个
要抓取的位置（依旧底盘加转盘一起动），再次给我发0xAA，我抓完发送0x67……到了放置时你先移动到第一
个要放置的位置（依旧底盘转盘一起），停稳后给我发0xBB，我执行放置，放置完成后发0x68给你，你继续……直到结束*/

#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_uart.h"
#include "usart.h"
#include "../inc/bsp_vision.h"
#include "../inc/bsp_plate.h"

int _write(int file, char *ptr, int len) //串口printf（视觉口是单向的，这里不发东西）
{
    (void)file;
    (void)ptr;
    return len;
}

uint8_t receiveData[10];
VISIONFRAME visionFrame;          //收集视觉数据帧
volatile uint8_t grabOrder[3] = {0,0,0}; //储存物料抓取顺序（颜色）
volatile uint8_t orderReady = 0;

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    //串口2：算法通信
    if(huart->Instance == USART2) {
        if (receiveData[0] == 0xAA&&receiveData[1] == 0x55&&receiveData[8] == 0x0D&&receiveData[9] == 0x0A) {

            uint8_t sum = (uint8_t)(receiveData[2] + receiveData[3] + receiveData[4]
                                  + receiveData[5] + receiveData[6]) & 0xFF;

            if (sum == receiveData[7]) {          // 校验
                visionFrame.type  = receiveData[2];
                visionFrame.d0    = receiveData[3];
                visionFrame.d1    = receiveData[4];
                visionFrame.d2    = receiveData[5];
                visionFrame.d3    = receiveData[6];
                visionFrame.tick  = HAL_GetTick();
                visionFrame.valid = 1;
                if (receiveData[2] == 0x05) {     // 无目标：清掉，别用旧数据
                    visionFrame.valid = 0;
                }
                if (receiveData[2] == 0x01) {     // 扫码结果：三个颜色
                    if (receiveData[3]>=1&&receiveData[3]<=3&&receiveData[4]>=1&&receiveData[4]<=3&&receiveData[5]>=1&&receiveData[5]<=3) {
                        grabOrder[0] = receiveData[3];
                        grabOrder[1] = receiveData[4];
                        grabOrder[2] = receiveData[5];
                        orderReady = 1;
                    }
                }
            }
        }
        HAL_UART_Receive_DMA(&huart2, receiveData, 10);   // 重新开接收，不然只能收一帧
    }
    // 串口1：机械臂通信
    else if(huart->Instance == USART1) {
        Plate_Receive();
    }
}

VISIONFRAME* Vision_GetLatest(void) {
    if (visionFrame.valid == 0) return 0;
    if (HAL_GetTick()-visionFrame.tick > 800) return 0;   // 视觉建议 500~1000ms，别用 300ms（会误判掉线）
    return &visionFrame;
}
