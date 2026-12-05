/**
 * @file    bsp_i2c.h
 * @brief   I2C 板级封装：把 HAL 的 Mem_Read/Write 收口成三个函数
 *
 * 设计目的：
 *   - 上层（如 MPU6050 驱动）不直接依赖 HAL 与 hi2c1，换总线只改这里；
 *   - 统一超时（10ms）与返回码，失败能快速返回，不卡 5ms 插补；
 *   - 地址统一用 8 位写地址（0x68 << 1 = 0xD0）。
 */

#ifndef BSP_I2C_H
#define BSP_I2C_H

#include <stdint.h>

/* 单次传输超时（ms）。400kHz 读 14 字节约 0.35ms，10ms 余量充足 */
#define BSP_I2C_TIMEOUT_MS   10u

typedef enum {
    BSP_I2C_OK = 0,
    BSP_I2C_ERR,            /* NAK / 总线错误 */
    BSP_I2C_TIMEOUT,        /* 超时（多半是断线或没上拉） */
    BSP_I2C_BUSY,           /* 总线忙 */
    BSP_I2C_ERR_PARAM       /* 参数非法 */
} bsp_i2c_result_t;

/**
 * @brief 初始化 I2C1（内部调用 MX_I2C1_Init）
 * @note  在 main 里用它替换 MX_I2C1_Init()，上层就不用包含 i2c.h
 */
void bsp_i2c_init(void);

/**
 * @brief 写寄存器
 * @param addr8 8 位写地址（MPU6050 为 0xD0）
 * @param reg   寄存器地址
 * @param p     数据指针
 * @param n     字节数
 */
bsp_i2c_result_t bsp_i2c_write_reg(uint8_t addr8, uint8_t reg, const uint8_t *p, uint16_t n);

/**
 * @brief 读寄存器（连续读）
 * @param addr8 8 位写地址
 * @param reg   起始寄存器地址
 * @param p     接收缓冲区
 * @param n     字节数
 */
bsp_i2c_result_t bsp_i2c_read_reg(uint8_t addr8, uint8_t reg,uint8_t *p, uint16_t n);

/**
 * @brief 探测设备是否应答（相当于 I2C 的 ping）
 * @param trials 重试次数，一般给 2~3
 * @return BSP_I2C_OK 表示从机有应答
 */
bsp_i2c_result_t bsp_i2c_is_ready(uint8_t addr8, uint32_t trials);

#endif /* BSP_I2C_H */