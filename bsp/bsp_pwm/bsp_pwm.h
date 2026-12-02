#ifndef BSP_PWM_H
#define BSP_PWM_H

#include <stdint.h>
#include <stdbool.h>
#include "tim.h"

/* 物理通道号与引脚（由 TIM3 决定，固定不变）：
 *   1 = PA6 (TIM3_CH1)
 *   2 = PA7 (TIM3_CH2)
 *   3 = PB0 (TIM3_CH3)
 *   4 = PB1 (TIM3_CH4)
 *
 * 逻辑关节编号：代码里只写关节名，实际接到哪个物理通道由
 * bsp_pwm.c 里的 servo_joint_channel[] 接线表决定。
 */
typedef enum
{
    SERVO_BASE     = 0, //底座
    SERVO_SHOULDER = 1, //肩
    SERVO_ELBOW    = 2, //肘
    SERVO_CLAW     = 3, //爪
    SERVO_JOINT_COUNT
} servo_joint_t;

//各关节零点角度（0.1度）：上电和回零都以这张表为准
extern const int16_t servo_zero_angle[SERVO_JOINT_COUNT];

//初始四路舵机
void BSP_PWM_Init(void);

//按物理通道设置脉宽（ch: 1~4，pulse_us: 500~2500）
void BSP_PWM_SetPulse(uint8_t ch, uint16_t pulse_us);

//按逻辑关节设置角度（angle_01deg: 0.1度，范围见标定表）
void BSP_PWM_SetJointAngle(servo_joint_t joint, int16_t angle_01deg);

#endif // BSP_PWM_H
