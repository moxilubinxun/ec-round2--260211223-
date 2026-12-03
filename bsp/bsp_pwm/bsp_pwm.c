#include "bsp_pwm.h"
#include <stdint.h>

//舵机PWM使用TIM3：CH1~CH4 对应 PA6/PA7/PB0/PB1

/* 关节 -> 物理通道接线表（按实际接线修改！）
 * 下标 = servo_joint_t（0=底座，1=肩，2=肘，3=爪）
 * 值   = 物理通道号（1=PA6，2=PA7，3=PB0，4=PB1）
 */
static const uint8_t servo_joint_channel[SERVO_JOINT_COUNT] = {
    [SERVO_BASE]     = 1, //底座 -> PA6 (TIM3_CH1)
    [SERVO_SHOULDER] = 2, //肩   -> PA7 (TIM3_CH2)
    [SERVO_ELBOW]    = 3, //肘   -> PB0 (TIM3_CH3)
    [SERVO_CLAW]     = 4, //爪   -> PB1 (TIM3_CH4)
};

//参数
typedef struct
{
    int16_t min_angle_01deg; //最小角度（0.1度）
    int16_t max_angle_01deg; //最大角度（0.1度）
    int16_t min_pulse_us;    //最小脉宽
    int16_t max_pulse_us;    //最大脉宽
    int8_t  direction;       //方向，1正向，-1反向
} PWM_Calibration_t;



//四路舵机参数（下标 = servo_joint_t）
static PWM_Calibration_t pwm_calibrations[SERVO_JOINT_COUNT] = {

    {-1800, 1800,  500, 2500,  1}, //底座
    { 0,  1800,  500, 2500,  1}, //肩
    { 0,  1800,  500, 2500,  1}, //肘
    { 0,  900, 1000, 2000,  1}  //爪
};

//各关节零点角度（0.1度）：上电、回零、T2初始位置都引用这张表
const int16_t servo_zero_angle[SERVO_JOINT_COUNT] = {
    [SERVO_BASE]     = 0,   //1500us：连续旋转舵机的停止点
    [SERVO_SHOULDER] = 1400,
    [SERVO_ELBOW]    = 1200,
    [SERVO_CLAW]     = 300,
};

//物理通道号(1-4)映射到TIM通道
static uint32_t pwm_tim_channel(uint8_t ch)
{
    switch (ch)
    {
        case 1: return TIM_CHANNEL_1;
        case 2: return TIM_CHANNEL_2;
        case 3: return TIM_CHANNEL_3;
        case 4: return TIM_CHANNEL_4;
        default: return 0U;
    }
}

void BSP_PWM_Init(void)
{//启动PWM，并直接输出各关节零点
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_4);

    for (uint8_t i = 0; i < SERVO_JOINT_COUNT; i++)
    {
        BSP_PWM_SetJointAngle((servo_joint_t)i, servo_zero_angle[i]);
    }
}

void BSP_PWM_SetPulse(uint8_t ch, uint16_t pulse_us)
{
    if (ch < 1 || ch > 4) return; //通道号错误

    //保护：脉宽限制在500~2500us
    if (pulse_us < 500) pulse_us = 500;
    if (pulse_us > 2500) pulse_us = 2500;

    __HAL_TIM_SET_COMPARE(&htim3, pwm_tim_channel(ch), pulse_us);
}

void BSP_PWM_SetJointAngle(servo_joint_t joint, int16_t angle_01deg)
{
    if ((unsigned)joint >= SERVO_JOINT_COUNT) return; //关节号错误
    const PWM_Calibration_t *cal = &pwm_calibrations[joint];



    //角度限制
    if (angle_01deg < cal->min_angle_01deg) angle_01deg = cal->min_angle_01deg;
    if (angle_01deg > cal->max_angle_01deg) angle_01deg = cal->max_angle_01deg;
    //线性映射计算
    int32_t angle_span = (int32_t)cal->max_angle_01deg - cal->min_angle_01deg;
    int32_t pulse_span = (int32_t)cal->max_pulse_us - cal->min_pulse_us;
    int32_t pulse = 0;

    if (cal->direction >= 0)
    {
        pulse = cal->min_pulse_us + (int32_t)(angle_01deg - cal->min_angle_01deg) * pulse_span / angle_span;
    }
    else
    {
        pulse = cal->max_pulse_us - (int32_t)(angle_01deg - cal->min_angle_01deg) * pulse_span / angle_span;
    }

    BSP_PWM_SetPulse(servo_joint_channel[joint], (uint16_t)pulse);
}
