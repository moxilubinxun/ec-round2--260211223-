#ifndef APP_T2_H
#define APP_T2_H

#include<stdint.h>
#include<stdbool.h>

//状态位
#define T2_STATEUS_MOVING 0x01//运动
#define T2_STATEUS_HOMING 0x02//回零

void T2_goHome(void);//回零
void T2_Init(void);//初始化

//任务函数输入角度，总时间ms, 哪个曲线（1梯形，2S形）
void T2_Settarget(const int16_t target_angle[4],uint16_t duration_ms,uint8_t profile_type);

//插补
void T2_Update_5ms(void);

uint8_t T2_GetState(void);//获取状态
bool T2_IsMoving(void);//是否运动中
#endif // APP_T2_H