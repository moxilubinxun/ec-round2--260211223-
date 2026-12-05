#ifndef MPU6050_H
#define MPU6050_H
#include "main.h"
#include <stdint.h>
#include <stdbool.h>

#define MPU6050_ADDRESS  0x68 // i2c 7 位地址
#define MPU6050_I2C_ADDR_W (MPU6050_ADDRESS << 1) // 8 位写地址 0xD0

typedef enum {
    MPU6050_OK = 0,  // 成功
    MPU6050_ERR,     // 失败
    MPU6050_ERR_PARAM,  // 参数错误
    MPU6050_ERR_ID, // ID错误
    MPU6050_ERR_CALIB_MOTION,  // 校准时有运动
    MPU6050_ERR_I2C            // I2C 通信失败
} mpu6050_result_t;


typedef struct {
    int16_t ax_raw, ay_raw, az_raw;//加速度原始值
    int16_t gx_raw, gy_raw, gz_raw;//陀螺仪原始值
    float   ax_g,  ay_g,  az_g;//加速度单位g
    float   gx_dps, gy_dps, gz_dps;//陀螺仪单位dps
    float   roll, pitch, yaw;//欧拉角
} mpu6050_sample_t;


typedef struct {
    float   pitch_deg;//俯仰角
    float   pitch_zero_deg;//俯仰角零点
    bool    pitch_inited;//俯仰角是否已用加速度定过初值
    float   gyro_bias_dps[3];//陀螺仪三轴零偏（dps）
    bool    fault;//故障标志
    uint8_t fail_count;//连续失败计数
} mpu6050_t;

mpu6050_result_t mpu6050_init(mpu6050_t *dev);//初始化MPU6050
mpu6050_result_t mpu6050_calibrate_static(mpu6050_t *dev, uint16_t samples);// 静止零偏校准
bool             mpu6050_read(mpu6050_t *dev, mpu6050_sample_t *out);//读取一次数据并换算成物理量
bool             mpu6050_update_pitch(mpu6050_t *dev, const mpu6050_sample_t *s, float dt_s, float *pitch_deg);//计算俯仰角
void             mpu6050_set_pitch_zero(mpu6050_t *dev);// 把当前倾角设为机械零位
int16_t          mpu6050_pitch_01deg(const mpu6050_t *dev);//取相对零位的倾角
bool             mpu6050_is_fault(const mpu6050_t *dev);//是否故障
void             mpu6050_clear_fault(mpu6050_t *dev);//清除故障标志

#endif /* MPU6050_H */