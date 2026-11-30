#ifndef BSP_PWM_H
#define BSP_PWM_H

#include <stdint.h>
#include <stdbool.h>
#include "tim.h"

//定义四个通道号（1-4），内部映射到 TIM3_CH1~CH4
#define PWM_CHANNEL_1 1u //底座
#define PWM_CHANNEL_2 2u //肩
#define PWM_CHANNEL_3 3u //肘
#define PWM_CHANNEL_4 4u //爪

//初始四路舵机
void BSP_PWM_Init(void);

//设置脉宽微秒级（ch:通道号1-4，pulse_us:脉宽微秒数500-2500）
void SetPUlse(uint8_t ch, uint16_t pulse_us);

//设置角度(ch:通道号1-4，angle_01deg:角度0.1度，范围见内部标定表)
void BSP_PWM_SetAngle(uint8_t ch, int16_t angle_01deg);

#endif // BSP_PWM_H
