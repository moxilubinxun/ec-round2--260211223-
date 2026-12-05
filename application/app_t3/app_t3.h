#ifndef APP_T3_H
#define APP_T3_H

#include <stdint.h>
#include <stdbool.h>

//状态位定义
#define bit0_MODE (1<<0) //bit0: 模式选择，0=手动，1=自动
#define bit1_HOMING (1<<1) //bit1: 回零状态
#define bit2_FAULT (1<<2) //bit2: 故障状态
#define bit3_MOVING (1<<3) //bit3: 运动状态
#define bit4_i2c_FAIL (1<<4) //bit4: i2c传感器失败
#define bit5_TIMEOUT (1<<5) //bit5: 超时指令

void T3_init(void);//初始化控制器
void T3_set_mode(bool auto_mode);//设置模式，true=自动，false=手动
void T3_set_gohome(void);//设置回零状态
void T3_set_target(const int16_t target_angle[4], uint16_t duration_ms, uint8_t profile_type);//设置目标角度，时间ms，曲线类型（1=梯形，2=S形）
void T3_clear_fault(void);//清除故障状态
void T3_update_5ms(void);//每5ms调用一次，更新状态机

uint8_t T3_get_status(void);//获取状态位
#endif // APP_T3_H