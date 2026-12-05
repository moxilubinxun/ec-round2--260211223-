#ifndef APP_T2_H
#define APP_T2_H

#include<stdint.h>
#include<stdbool.h>



void T2_goHome(void);//回零
void T2_Init(void);//初始化

//任务函数输入角度，总时间ms, 哪个曲线（1梯形，2S形）
void T2_Settarget(const int16_t target_angle[4],uint16_t duration_ms,uint8_t profile_type);

//插补
void T2_Update_5ms(void);


bool T2_IsMoving(void);//是否运动中

int16_t T2_GetTarget(uint8_t joint);//取目标角度（0.1度）
int16_t T2_GetAngle(uint8_t joint);//取当前角度（0.1度）
#endif // APP_T2_H