#ifndef APP_T4_H
#define APP_T4_H

#include <stdint.h>
#include <stdbool.h>

/** @brief 初始化 + 静止校准（阻塞约 5 秒，只能在 main 启动阶段调用） */
void T4_Init(void);

/** @brief 把当前姿态设为机械零位（机械臂回到零位后再调用） */
void T4_SetZero(void);

/** @brief 每 5ms 调用一次：读传感器、滤波、限频打印 */
void T4_Update_5ms(void);

/** @brief 是否处于安全态（I2C 故障已锁存）。true 时主循环应停止推进插补 */
bool T4_IsSafe(void);

/** @brief 清除故障（需确认传感器已恢复） */
void T4_ClearFault(void);

/** @brief 取实测倾角，单位 0.1°（相对零位） */
int16_t T4_GetPitch01(void);

#endif /* APP_T4_H */