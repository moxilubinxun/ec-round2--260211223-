/**
 * @file    bsp_i2c.c
 * @brief   I2C 板级封装实现（I2C1，400kHz，由 CubeMX 配置）
 */

#include "bsp_i2c.h"
#include "i2c.h"        /* hi2c1、MX_I2C1_Init、I2C_MEMADD_SIZE_8BIT */

#include <stddef.h>

/* HAL 状态 → 自己的返回码 */
static bsp_i2c_result_t map_status(HAL_StatusTypeDef st)
{
    switch (st) {
    case HAL_OK:      return BSP_I2C_OK;
    case HAL_TIMEOUT: return BSP_I2C_TIMEOUT;
    case HAL_BUSY:    return BSP_I2C_BUSY;
    default:          return BSP_I2C_ERR;
    }
}

void bsp_i2c_init(void)
{
    MX_I2C1_Init();
}

bsp_i2c_result_t bsp_i2c_write_reg(uint8_t addr8, uint8_t reg,const uint8_t *p, uint16_t n)
{
    if ((p == NULL) || (n == 0u)) {
        return BSP_I2C_ERR_PARAM;
    }

    return map_status(HAL_I2C_Mem_Write(&hi2c1, (uint16_t)addr8, reg,I2C_MEMADD_SIZE_8BIT,(uint8_t *)p, n,BSP_I2C_TIMEOUT_MS));
}

bsp_i2c_result_t bsp_i2c_read_reg(uint8_t addr8, uint8_t reg,uint8_t *p, uint16_t n)
{
    if ((p == NULL) || (n == 0u)) {
        return BSP_I2C_ERR_PARAM;
    }

    return map_status(HAL_I2C_Mem_Read(&hi2c1, (uint16_t)addr8, reg,I2C_MEMADD_SIZE_8BIT, p, n, BSP_I2C_TIMEOUT_MS));
}

bsp_i2c_result_t bsp_i2c_is_ready(uint8_t addr8, uint32_t trials)
{
    return map_status(HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)addr8, trials, BSP_I2C_TIMEOUT_MS));
}