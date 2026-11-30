#include "app_t2.h"
#include "bsp_pwm.h"
#include <stdlib.h>

//运动状态变量
static int16_t start_angle[4];//起始角度
static int16_t target_angle[4];//目标角度
static int16_t current_angle[4];//当前角度
static uint16_t total_time_ms;//总时间
static uint16_t current_time_ms;//已用时间
static uint8_t current_profile;//曲线类型，1梯形，2S形
static uint8_t t2_status = 0;//状态位，T2_STATEUS_MOVING/T2_STATEUS_HOMING
static bool is_moving = false;//是否运动中

//S形曲线参数,5次多项式
static float SCurve(float t){
    if(t < 0.0f) return 0.0f;
    if(t > 1.0f) return 1.0f;
    return t*t*t*(t*(t*6.0f- 15.0f)+10.0f);
}

//梯形曲线参数 匀加速-匀速-匀减速
static float TrapezoidalCurve(float t) {
    if(t < 0.0f) return 0.0f;
    if(t > 1.0f) return 1.0f;
    float t_acc= 0.2f; // 加速时间占总时间的比例20%
    float v_max= 1.0f / (1.0f - t_acc); // 最大速度

    if(t < t_acc) {
        return 0.5f * v_max * (t*t) / t_acc; // 匀加速阶段
    } else if(t < 1.0f - t_acc) {
        return v_max * (t - 0.5f * t_acc); // 匀速阶段
    } else {
        float t_dec= 1.0f - t; // 剩余时间
        return 1.0f - 0.5f * v_max * (t_dec*t_dec) / t_acc; // 匀减速阶段
    }
}

void T2_Init(void){
    t2_status = 0;
    is_moving = false;
    for (uint8_t i = 0; i < 4; i++) {
        start_angle[i] = 0;
        target_angle[i] = 0;
        current_angle[i] = 0;
    }
}

void T2_goHome(void){
    t2_status |= T2_STATEUS_HOMING;//设置回零状态
    int16_t home_angle[4] = {0, 0, 0, 0};
    T2_Settarget(home_angle, 2000, 2); //回零
}

void T2_Settarget(const int16_t target[4], uint16_t duration_ms, uint8_t profile_type){
    int16_t max_delta = 0;//最大角度差，用于估算总时间
    for (uint8_t i = 0; i < 4; i++) {
        start_angle[i] = current_angle[i];//记录当前角度为起始角度
        target_angle[i] = target[i];//保存目标角度

        //找到时间最长的
        int16_t delta = abs(target_angle[i] - start_angle[i]);
        if (delta > max_delta) {
            max_delta = delta;
        }
    }
    //计算总时间
    if (duration_ms == 0) {
        total_time_ms = max_delta * 10; //每度10ms
        if (total_time_ms < 20) total_time_ms = 20; //最小20ms
    } else {
        total_time_ms = duration_ms;//指定时间
    }
    current_time_ms = 0;//重置已用时间
    current_profile = profile_type;//保存曲线类型 1梯形，2S形
    is_moving = true;
    t2_status |= T2_STATEUS_MOVING;//设置运动状态
    t2_status &= ~T2_STATEUS_HOMING;//清除回零状态
}

void T2_Update_5ms(void){
    if (!is_moving) return;//如果没有运动，直接返回

    current_time_ms += 5;//每5ms调用一次

    //时间到了，就退出
    if (current_time_ms >= total_time_ms) {
        current_time_ms = total_time_ms;
        is_moving = false;
        t2_status &= ~T2_STATEUS_MOVING; //清除运动状态
    }

    //时间t归一化到0~1
    float t = (float)current_time_ms / total_time_ms;
    float curve_value = 0.0f;

    if (current_profile == 1) {
        curve_value = TrapezoidalCurve(t);
    } else if (current_profile == 2) {
        curve_value = SCurve(t);
    }

    //计算当前角度并设置PWM
    for (uint8_t i = 0; i < 4; i++) {
        current_angle[i] = start_angle[i] + (int16_t)((target_angle[i] - start_angle[i]) * curve_value);
        BSP_PWM_SetJointAngle((servo_joint_t)i, current_angle[i]);
    }
}

uint8_t T2_GetState(void){
    return t2_status;
}

bool T2_IsMoving(void){
    return is_moving;
}