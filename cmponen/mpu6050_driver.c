#include "mpu6050_driver.h"
#include "math.h"
#include "stdlib.h"
#include "stdio.h"
#include "bsp_i2c.h"


#define MPU6050_WHO_AM_I          0x75//器件 ID 寄存器（应读到 0x68）
#define MPU6050_SMPLRT_DIV        0x19//采样率分频器寄存器
#define MPU6050_PWR_MGMT_1        0x6B//电源管理
#define MPU6050_CONFIG            0x1A//低通滤波寄存器
#define MPU6050_GYRO_CONFIG       0x1B//陀螺仪配置
#define MPU6050_ACCEL_CONFIG      0x1C//加速度计配置
#define MPU6050_FIFO_EN           0x23//FIFO使能

#define MPU6050_INTBP_CFG_REG     0X37//中断引脚配置寄存器
#define MPU6050_INT_ENABLE        0x38//中断使能寄存器

#define MPU6050_ACCEL_XOUT_H      0x3B//加速度计X轴高字节寄存器
#define MPU6050_ACCEL_XOUT_L      0x3C//加速度计X轴低字节寄存器
#define MPU6050_ACCEL_YOUT_H      0x3D//加速度计Y轴高字节寄存器
#define MPU6050_ACCEL_YOUT_L      0x3E//加速度计Y轴低字节寄存器
#define MPU6050_ACCEL_ZOUT_H      0x3F//加速度计Z轴高字节寄存器
#define MPU6050_ACCEL_ZOUT_L      0x40//加速度计Z轴低字节寄存器
#define MPU6050_TEMP_OUT_H        0x41//温度传感器高字节寄存器
#define MPU6050_TEMP_OUT_L        0x42//温度传感器低字节寄存器
#define MPU6050_GYRO_XOUT_H       0x43//陀螺仪X轴高字节寄存器
#define MPU6050_GYRO_XOUT_L       0x44//陀螺仪X轴低字节寄存器
#define MPU6050_GYRO_YOUT_H       0x45//陀螺仪Y轴高字节寄存器
#define MPU6050_GYRO_YOUT_L       0x46//陀螺仪Y轴低字节寄存器
#define MPU6050_GYRO_ZOUT_H       0x47//陀螺仪Z轴高字节寄存器
#define MPU6050_GYRO_ZOUT_L       0x48//陀螺仪Z轴低字节寄存器
#define MPU6050_SIGNAL_PATH_RESET 0x68//信号路径复位寄存器

#define GYRO_LSB_PER_DPS    65.5f      /* ±500 dps */
#define ACCEL_LSB_PER_G     16384.0f   /* ±2 g */
#define RAD_TO_DEG          57.295779513f
#define FAIL_LIMIT          3u         /* 连续失败 3 次 → 锁存故障 */

//读写
static bool write_reg(uint8_t reg, uint8_t val)
{
    return (bsp_i2c_write_reg(MPU6050_I2C_ADDR_W, reg, &val, 1u) == BSP_I2C_OK);
}
static bool read_reg(uint8_t reg, uint8_t *buf, uint16_t n)
{
    return (bsp_i2c_read_reg(MPU6050_I2C_ADDR_W, reg, buf, n) == BSP_I2C_OK);
}
static bool read_regs(uint8_t reg, uint8_t *buf, uint16_t n)
{
    return read_reg(reg, buf, n);
}


// 错误计数与故障锁存
static void note_fail(mpu6050_t *d)
{
    if (d->fail_count < 255u)// 防止溢出
    {
        d->fail_count++;// 连续失败计数
    }
    if (d->fail_count >= FAIL_LIMIT) // 连续失败 3 次就锁存故障
    {
        d->fault = true;
    }
}
static void note_ok(mpu6050_t *d)
{
    d->fail_count = 0u;// 连续成功就清零
}


// 读取原始加速度和陀螺仪数据
static bool read_raw_axes(int16_t raw[6])
{
    uint8_t b[14];
    if (!read_regs(MPU6050_ACCEL_XOUT_H, b, 14u)) {
        return false;
    }
    raw[0] = (int16_t)(((uint16_t)b[0]  << 8) | b[1]);
    raw[1] = (int16_t)(((uint16_t)b[2]  << 8) | b[3]);
    raw[2] = (int16_t)(((uint16_t)b[4]  << 8) | b[5]);
    raw[3] = (int16_t)(((uint16_t)b[8]  << 8) | b[9]);
    raw[4] = (int16_t)(((uint16_t)b[10] << 8) | b[11]);
    raw[5] = (int16_t)(((uint16_t)b[12] << 8) | b[13]);
    return true;
}


// 初始化 MPU6050
mpu6050_result_t mpu6050_init(mpu6050_t *d)
{
    if (d == NULL) {
        return MPU6050_ERR_PARAM;
    }
    d->fault          = false;
    d->fail_count     = 0u;
    d->pitch_deg      = 0.0f;
    d->pitch_zero_deg = 0.0f;
    d->pitch_inited   = false;
    for (uint8_t i = 0; i < 3u; i++) {
        d->gyro_bias_dps[i] = 0.0f;
    }
    if (bsp_i2c_is_ready(MPU6050_I2C_ADDR_W, 3u) != BSP_I2C_OK) {
        return MPU6050_ERR_I2C;
    }
    uint8_t who = 0u;
    if (!read_regs(MPU6050_WHO_AM_I, &who, 1u)) {
        return MPU6050_ERR_I2C;
    }

    /* MPU6050 = 0x68，MPU6500 = 0x70，MPU9250 = 0x71，寄存器映射兼容 */
    if ((who != 0x68U) && (who != 0x70U) && (who != 0x71U)) {
        return MPU6050_ERR_ID;
    }

    if (!write_reg(MPU6050_PWR_MGMT_1, 0x80U)) {     /* 软复位 */
        return MPU6050_ERR_I2C;
    }
    HAL_Delay(100u);
    if (!write_reg(MPU6050_PWR_MGMT_1, 0x01U)) {     /* 唤醒 + PLL */
        return MPU6050_ERR_I2C;
    }
    HAL_Delay(10u);
    if (!write_reg(MPU6050_SMPLRT_DIV, 9U)) {        /* 100Hz */
        return MPU6050_ERR_I2C;
    }
    if (!write_reg(MPU6050_CONFIG, 0x03U)) {         /* DLPF 44Hz */
        return MPU6050_ERR_I2C;
    }
    if (!write_reg(MPU6050_GYRO_CONFIG, 0x08U)) {    /* ±500 dps */
        return MPU6050_ERR_I2C;
    }
    if (!write_reg(MPU6050_ACCEL_CONFIG, 0x00U)) {   /* ±2 g */
        return MPU6050_ERR_I2C;
    }
    return MPU6050_OK;
}


// 静止零偏校准
mpu6050_result_t mpu6050_calibrate_static(mpu6050_t *d, uint16_t samples)
{
    (void)samples;
    if (d == NULL) {
        return MPU6050_ERR_PARAM;
    }
    return MPU6050_OK;
}

// 读取一次数据并换算成物理量
bool mpu6050_read(mpu6050_t *d, mpu6050_sample_t *o)
{
    int16_t raw[6];
    if ((d == NULL) || (o == NULL)) {
        return false;
    }
    if (!read_raw_axes(raw)) {
        note_fail(d);
        return false;
    }
    note_ok(d);
    o->ax_raw = raw[0];//加速度原始值
    o->ay_raw = raw[1];//加速度原始值
    o->az_raw = raw[2];//加速度原始值
    o->gx_raw = raw[3];//角速度原始值
    o->gy_raw = raw[4];//角速度原始值
    o->gz_raw = raw[5];//角速度原始值
    o->ax_g = (float)raw[0] / ACCEL_LSB_PER_G;//加速度单位g
    o->ay_g = (float)raw[1] / ACCEL_LSB_PER_G;//加速度单位g
    o->az_g = (float)raw[2] / ACCEL_LSB_PER_G;//加速度单位g
    o->gx_dps = (float)raw[3] / GYRO_LSB_PER_DPS;//角速度单位dps
    o->gy_dps = (float)raw[4] / GYRO_LSB_PER_DPS;//角速度单位dps
    o->gz_dps = (float)raw[5] / GYRO_LSB_PER_DPS;//角速度单位dps
    return true;
}

// 计算俯仰角
bool mpu6050_update_pitch(mpu6050_t *d, const mpu6050_sample_t *s, float dt, float *pitch)
{
    (void)dt;                                   /* 无滤波版不需要时间步长 */
    if ((d == NULL) || (s == NULL) || (pitch == NULL)) {
        return false;
    }
    const float horiz = sqrtf(s->ax_g * s->ax_g + s->az_g * s->az_g);
    const float acc   = atan2f(s->ay_g, horiz) * RAD_TO_DEG;
    d->pitch_deg = acc;
    *pitch = d->pitch_deg - d->pitch_zero_deg;
    return true;
}

// 把当前倾角设为机械零位
void mpu6050_set_pitch_zero(mpu6050_t *d)
{
    if (d != NULL) {
        d->pitch_zero_deg = d->pitch_deg;
    }
}
int16_t mpu6050_pitch_01deg(const mpu6050_t *d)
{
    if (d == NULL) {
        return 0;
    }
    float v = d->pitch_deg - d->pitch_zero_deg;
    if (v > 3276.7f)  { v = 3276.7f; }
    if (v < -3276.8f) { v = -3276.8f; }
    return (int16_t)(v * 10.0f);
}


// 故障标志
bool mpu6050_is_fault(const mpu6050_t *d)
{
    return (d != NULL) ? d->fault : true;
}
void mpu6050_clear_fault(mpu6050_t *d)
{
    if (d != NULL) {
        d->fault      = false;
        d->fail_count = 0u;
    }
}