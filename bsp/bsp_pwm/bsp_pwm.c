#include "bsp_pwm.h"
#include <stdint.h>

//舵机PWM使用TIM3：CH1~CH4 对应 PA6/PA7/PB0/PB1
//参数
typedef struct
{
    int16_t min_angle_01deg; //最小角度（0.1度）
    int16_t max_angle_01deg; //最大角度（0.1度）
    int16_t min_pulse_us;    //最小脉宽
    int16_t max_pulse_us;    //最大脉宽
    int8_t  direction;       //方向，1正向，-1反向
} PWM_Calibration_t;

//四路舵机参数
static PWM_Calibration_t pwm_calibrations[4] = {

    {-1800, 1800,  500, 2500,  1}, //通道1，底座
    { -900,  900,  500, 2500,  1}, //通道2，肩
    { -900,  900,  500, 2500,  1}, //通道3，肘
    { -450,  450, 1000, 2000,  1}  //通道4，爪
};

//通道号(1-4)映射到TIM通道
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
{//启动PWM
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_4);
//上电默认中值
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 1500);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, 1500);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, 1500);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_4, 1500);
}

void SetPUlse(uint8_t ch, uint16_t pulse_us)
{
    if (ch < 1 || ch > 4) return; //通道号错误

    //保护：脉宽限制在500~2500us
    if (pulse_us < 500) pulse_us = 500;
    if (pulse_us > 2500) pulse_us = 2500;

    __HAL_TIM_SET_COMPARE(&htim3, pwm_tim_channel(ch), pulse_us);
}

void BSP_PWM_SetAngle(uint8_t ch, int16_t angle_01deg)
{
    if (ch < 1 || ch > 4) return; //通道号错误
    const PWM_Calibration_t *cal = &pwm_calibrations[ch - 1]; //获取通道参数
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

    SetPUlse(ch, (uint16_t)pulse);
}
