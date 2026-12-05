/**
 * @file    app_t4.c
 * @brief   T4 姿态检测（静态读取版）：初始化、校准、滤波、串口显示、故障安全态
 */

#include "app_t4.h"
#include "mpu6050_driver.h"
#include "bsp_i2c.h"
#include "app_t2.h"
#include "app_t3.h"
#include "bsp_pwm.h"

#include <stdio.h>

#define PRINT_PERIOD_MS   1000u      /* 200 → 1000 */
#define PITCH_DT          0.005f    /* 5ms */
#define Q3_ZERO_01   (servo_zero_angle[SERVO_ELBOW])   /* = 1200 */

static mpu6050_t        s_imu;// MPU6050 传感器对象
static mpu6050_sample_t s_smp;// MPU6050 传感器采样对象

static bool     s_safe;             /* 安全态：冻结插补 */
static float    s_pitch;            /* 滤波后的角度（度） */
static uint32_t s_print_tick;// 上次打印时间戳（ms）
static int16_t  s_last_err = 32767;    /* ← 新增：记录上次打印的误差 */



/* 取肘关节（俯仰关节）的实际角，单位 0.1° */
#define PITCH_JOINT     SERVO_ELBOW

void T4_Init(void)
{
    s_safe = false;
    s_pitch = 0.0f;
    s_print_tick = 0u;

    mpu6050_result_t r = mpu6050_init(&s_imu);

    if (r != MPU6050_OK) {
        s_safe = true;
        printf("[T4] init FAILED, code=%d (3=ID 4=MOTION 5=I2C)\r\n", (int)r);
        return;
    }
    printf("[T4] MPU6050 OK\r\n");//

    // 静止校准（阻塞约 5 秒，只能在 main 启动阶段调用）
    printf("[T4] calibrating, keep still ~5s ...\r\n");
    r = mpu6050_calibrate_static(&s_imu, 2500u);

    if (r != MPU6050_OK) {
        s_safe = true;
        printf("[T4] calib FAILED, code=%d\r\n", (int)r);
        return;
    }
    printf("[T4] calib OK, bias=%d,%d,%d (0.01dps)\r\n",
           (int)(s_imu.gyro_bias_dps[0] * 100.0f),
           (int)(s_imu.gyro_bias_dps[1] * 100.0f),
           (int)(s_imu.gyro_bias_dps[2] * 100.0f));
}


void T4_SetZero(void)
{
    mpu6050_set_pitch_zero(&s_imu);
    printf("[T4] pitch zero set\r\n");
}

void T4_Update_5ms(void)
{
    if (s_safe) {
        return;
    }

    if (!mpu6050_read(&s_imu, &s_smp)) {
        if (mpu6050_is_fault(&s_imu)) {
            s_safe = true;
            printf("[T4] I2C FAULT -> SAFE STATE\r\n");
        }
        return;
    }

    (void)mpu6050_update_pitch(&s_imu, &s_smp, PITCH_DT, &s_pitch);

    const int16_t q_tgt = T2_GetTarget((uint8_t)PITCH_JOINT);
    const int16_t q_act = T2_GetAngle((uint8_t)PITCH_JOINT);

    const int16_t pitch_rel = mpu6050_pitch_01deg(&s_imu);
    const int16_t pitch     = (int16_t)(pitch_rel + Q3_ZERO_01);   /* 换到绝对坐标 */

    const int16_t err = (int16_t)(pitch - q_act);                  /* 绝对值相减 */

    /* 打印条件：满 1 秒，且误差有明显变化 */
    const uint32_t now = HAL_GetTick();
    if (((now - s_print_tick) >= PRINT_PERIOD_MS) &&
        ((err > s_last_err + 5) || (err < s_last_err - 5)))
    {
        s_print_tick = now;
        s_last_err   = err;
        printf("[T4] q3_tgt=%5d q3_act=%5d pitch=%5d err=%5d (0.1deg)\r\n",
               (int)q_tgt, (int)q_act, (int)pitch, (int)err);
    }
}

bool T4_IsSafe(void)
{
    return s_safe;
}

void T4_ClearFault(void)
{
    /* 先确认硬件回来了，再清故障 */
    if (bsp_i2c_is_ready(MPU6050_I2C_ADDR_W, 3u) == BSP_I2C_OK) {
        mpu6050_clear_fault(&s_imu);
        s_imu.pitch_inited = false;     /* 重新用加速度定初值，避免用旧积分 */
        s_safe = false;
        printf("[T4] fault cleared\r\n");
    } else {
        printf("[T4] still offline, cannot clear\r\n");
    }
}

int16_t T4_GetPitch01(void)
{
    return mpu6050_pitch_01deg(&s_imu);
}