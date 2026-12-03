//
// Created by 15594 on 2026/11/9.
//
// #include "usart.h"
// #include "../inc/Bluetooth.h"
//
// #include "../../../app/inc/app_motor.h"
// #include <stdint.h>
//
// uint8_t receive_Data[50];
//
// /* 回显用的独立缓冲：
//  * 不能直接把 receive_Data 交给 HAL_UART_Transmit_IT，因为下一句就会把它
//  * 重新武装给接收，发送没完成前可能被新收到的字节覆盖。 */
// static uint8_t s_echo_byte;
//
// void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
// {
//
//     if (huart->Instance != USART2)
//     {
//         return;
//     }
//
//     switch (receive_Data[0])
//     {
//         case 'F': Car_Forward();   break;
//         case 'B': Car_Backward();  break;
//         case 'R': Car_TurnRight(); break;
//         case 'L': Car_TurnLeft();  break;
//         case 'S': Car_Stop();      break;
//         default:                   break;
//     }
//
//     /* 原样回显一个字节，方便在串口助手里确认命令已被收到 */
//     s_echo_byte = receive_Data[0];
//     (void)HAL_UART_Transmit_IT(&huart2, &s_echo_byte, 1);
//
//     /* 重新武装接收（每次 1 字节） */
//     (void)HAL_UART_Receive_IT(&huart2, receive_Data, 1);
// }
//
// void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
// {
//     if (huart->Instance == USART2)
//     {
//         /* 溢出（ORE）等错误后必须重新开启接收，否则串口会“假死”：
//          * 现象是一开始能收，收几个字节后再也没反应。 */
//         __HAL_UART_CLEAR_OREFLAG(huart);
//         (void)HAL_UART_Receive_IT(&huart2, receive_Data, 1);
//     }
// }

// int _write(int file, char *ptr, int len)
// {
//     (void)file;
//     HAL_UART_Transmit(&huart2, (uint8_t *)ptr, len, 100);
//     return len;
// }
