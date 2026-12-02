#include "app_t3.h"
#include "app_t2.h"
#include "bsp_pwm.h"

typedef struct {
    int16_t min_angle;  // 最小角度
    int16_t max_angle;  // 最大角度
} T3_config_t;

static const T3_config_t t3_configs[4] = {
    {-1800, 1800}, // 底座
    {0, 1800},     // 肩
    {0, 1800},     // 肘
    {0, 900}       // 爪
};

static uint8_t t3_status = 0; // 状态位，bit0=模式选择，bit1=回零状态，bit2=故障状态，bit3=运动状态

void T3_init(void) {
    t3_status = 0; // 初始化状态位
    T2_Init(); // 初始化T2任务
}


// 设置模式，true=自动，false=手动
void T3_set_mode(bool auto_mode) {
    if (auto_mode) {
        t3_status |= bit0_MODE; // 设置为自动模式
    } else {
        t3_status &= ~bit0_MODE; // 设置为手动模式
    }
}

//清空故障状态
void T3_clear_fault(void) {
    t3_status &= ~bit2_FAULT; // 清除故障状态
}

//越限钳位并设置故障状态
void T3_set_target(const int16_t target_angle[4], uint16_t duration_ms, uint8_t profile_type){
    // 处于故障态，不动
    if (t3_status & bit2_FAULT) {
        return;
    }

    int16_t safe_target[4];
    bool limit_target = false;

    for (uint8_t i = 0; i < 4; i++) {
        // 越限钳位
        safe_target[i] = target_angle[i];
        if (target_angle[i] < t3_configs[i].min_angle) {
            safe_target[i] = t3_configs[i].min_angle;
            limit_target = true;
        } else if (target_angle[i] > t3_configs[i].max_angle) {
            safe_target[i] = t3_configs[i].max_angle;
            limit_target = true;
        } else {
            safe_target[i] = target_angle[i];
        }
    }

    // 如果有越限，设置故障状态
    if (limit_target) {
        t3_status |= bit2_FAULT; // 设置故障状态
    }

    T2_Settarget(safe_target, duration_ms, profile_type); // 调用T2任务设置目标角度

}

//上电默认回零
void T3_set_gohome(void) {
    if (t3_status & bit2_FAULT) {
        return; // 故障状态下不执行回零
    }

    int16_t home_angle[4];
    for (uint8_t i = 0; i < SERVO_JOINT_COUNT; i++) {
        home_angle[i] = servo_zero_angle[i]; // 设置回零角度（与上电零点同源）
    }

    t3_status |= bit1_HOMING; // 设置回零状态
    t3_status &= ~bit3_MOVING; // 清除运动状态
    T2_Settarget(home_angle, 2000, 2); // 调用T2任务设置回零目标角度，2秒，S形曲线
}

void T3_update_5ms(void) {
    T2_Update_5ms(); // 调用T2任务的插补更新函数

    // 更新状态位
    if (T2_IsMoving()) {
        t3_status |= bit3_MOVING; // 设置运动状态
    } else {
        t3_status &= ~bit3_MOVING; // 清除运动状态
        // 如果回零状态位被设置，且运动结束，则清除回零状态位
        if (t3_status & bit1_HOMING) {
            t3_status &= ~bit1_HOMING; // 清除回零状态
        }
    }
}

uint8_t T3_get_status(void) {
    return t3_status;
}

