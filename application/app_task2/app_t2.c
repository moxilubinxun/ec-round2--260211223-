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

    is_moving = false;
    for (uint8_t i = 0; i < SERVO_JOINT_COUNT; i++) {
        current_angle[i] = servo_zero_angle[i]; //各关节初始角 = 零点
        start_angle[i]   = servo_zero_angle[i];
        target_angle[i]  = servo_zero_angle[i];
    }
}

void T2_goHome(void){

    T2_Settarget(servo_zero_angle, 2000, 2); //回零（与上电零点同源）
}

void T2_Settarget(const int16_t target[4], uint16_t duration_ms, uint8_t profile_type){
    int16_t max_delta = 0;//最大角度差，用于估算总时间
    for (uint8_t i = 0; i < 4; i++) {
        start_angle[i] = current_angle[i];//记录当前角度为起始角度
        target_angle[i] = target[i];//保存目标角度

        //找出最大角度差（用于估算总时间）
        int16_t delta = abs(target_angle[i] - start_angle[i]);
        if (delta > max_delta) {
            max_delta = delta;
        }
    }
    //计算总时间
    if (duration_ms == 0) {
        total_time_ms = max_delta * 10; //每0.1度10ms（即每度100ms）
        if (total_time_ms < 20) total_time_ms = 20; //最小20ms
    } else {
        total_time_ms = duration_ms;//指定时间
    }
    current_time_ms = 0;//重置已用时间
    current_profile = profile_type;//保存曲线类型 1梯形，2S形
    is_moving = true;

}

void T2_Update_5ms(void){
    if (!is_moving) return;//如果没有运动，直接返回

    current_time_ms += 5;//每5ms调用一次

    //时间到了，就退出
    if (current_time_ms >= total_time_ms) {
        current_time_ms = total_time_ms;
        is_moving = false;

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



bool T2_IsMoving(void){
    return is_moving;
}

int16_t T2_GetTarget(uint8_t joint){
    return (joint < SERVO_JOINT_COUNT) ? target_angle[joint] : 0;
}

int16_t T2_GetAngle(uint8_t joint){
    return (joint < SERVO_JOINT_COUNT) ? current_angle[joint] : 0;
}