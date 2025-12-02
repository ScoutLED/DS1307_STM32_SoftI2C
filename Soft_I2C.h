/**
  ******************************************************************************
  * @file           : Soft_I2C.h
  * @brief          : Software I2C Master Library for STM32C0
  * @author         : Iwan Edogawa - ScoutLED
  * @date           : 2025
  * @target         : STM32C0 series (bit-bang I2C)
  ******************************************************************************
  */

#ifndef __SOFT_I2C_H
#define __SOFT_I2C_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>
#include <stdbool.h>
#include "stm32c0xx_hal.h"

/* Public defines ------------------------------------------------------------*/
#define SOFT_I2C_OK          0
#define SOFT_I2C_ERROR       1
#define SOFT_I2C_NACK        2
#define SOFT_I2C_TIMEOUT     3

// Default timing (for 100kHz at 48MHz system clock)
#define SOFT_I2C_DEFAULT_DELAY_US    5   // 5us delay ~ 100kHz
#define SOFT_I2C_TIMEOUT_MS          100

// Operation modes
typedef enum {
    SOFT_I2C_MODE_WRITE = 0,
    SOFT_I2C_MODE_READ  = 1
} Soft_I2C_Mode;

/* Public types --------------------------------------------------------------*/
typedef struct {
    GPIO_TypeDef* scl_port;
    uint16_t scl_pin;
    GPIO_TypeDef* sda_port;
    uint16_t sda_pin;
    uint32_t delay_us;      // Delay for bit timing
    uint32_t timeout_ms;    // Operation timeout
    uint8_t initialized;
} Soft_I2C;

/* Public function prototypes ------------------------------------------------*/

/**
  * @brief  Initialize software I2C interface
  * @param  i2c: Pointer to Soft_I2C structure
  * @param  scl_port: GPIO port for SCL pin
  * @param  scl_pin: GPIO pin for SCL pin
  * @param  sda_port: GPIO port for SDA pin
  * @param  sda_pin: GPIO pin for SDA pin
  * @param  delay_us: Delay in microseconds between bit operations
  * @param  timeout_ms: Operation timeout in milliseconds
  * @retval uint8_t: SOFT_I2C_OK if successful
  */
uint8_t Soft_I2C_Init(Soft_I2C* i2c, 
                     GPIO_TypeDef* scl_port, uint16_t scl_pin,
                     GPIO_TypeDef* sda_port, uint16_t sda_pin,
                     uint32_t delay_us, uint32_t timeout_ms);

/**
  * @brief  Initialize software I2C with default parameters
  * @param  i2c: Pointer to Soft_I2C structure
  * @param  scl_port: GPIO port for SCL pin
  * @param  scl_pin: GPIO pin for SCL pin
  * @param  sda_port: GPIO port for SDA pin
  * @param  sda_pin: GPIO pin for SDA pin
  * @retval uint8_t: SOFT_I2C_OK if successful
  */
uint8_t Soft_I2C_Init_Default(Soft_I2C* i2c,
                             GPIO_TypeDef* scl_port, uint16_t scl_pin,
                             GPIO_TypeDef* sda_port, uint16_t sda_pin);

/**
  * @brief  Check if device is connected at address
  * @param  i2c: Pointer to Soft_I2C structure
  * @param  address: 7-bit I2C address (without R/W bit)
  * @retval uint8_t: SOFT_I2C_OK if device responds
  */
uint8_t Soft_I2C_IsDeviceReady(Soft_I2C* i2c, uint8_t address);

/**
  * @brief  Write single byte to register
  * @param  i2c: Pointer to Soft_I2C structure
  * @param  address: 7-bit I2C address (without R/W bit)
  * @param  reg: Register address
  * @param  data: Data byte to write
  * @retval uint8_t: SOFT_I2C_OK if successful
  */
uint8_t Soft_I2C_WriteByte(Soft_I2C* i2c, uint8_t address, uint8_t reg, uint8_t data);

/**
  * @brief  Read single byte from register
  * @param  i2c: Pointer to Soft_I2C structure
  * @param  address: 7-bit I2C address (without R/W bit)
  * @param  reg: Register address
  * @param  data: Pointer to store read data
  * @retval uint8_t: SOFT_I2C_OK if successful
  */
uint8_t Soft_I2C_ReadByte(Soft_I2C* i2c, uint8_t address, uint8_t reg, uint8_t* data);

/**
  * @brief  Write multiple bytes to register
  * @param  i2c: Pointer to Soft_I2C structure
  * @param  address: 7-bit I2C address (without R/W bit)
  * @param  reg: Register address
  * @param  data: Pointer to data buffer
  * @param  length: Number of bytes to write
  * @retval uint8_t: SOFT_I2C_OK if successful
  */
uint8_t Soft_I2C_WriteBytes(Soft_I2C* i2c, uint8_t address, uint8_t reg, 
                           uint8_t* data, uint16_t length);

/**
  * @brief  Read multiple bytes from register
  * @param  i2c: Pointer to Soft_I2C structure
  * @param  address: 7-bit I2C address (without R/W bit)
  * @param  reg: Register address
  * @param  data: Pointer to data buffer
  * @param  length: Number of bytes to read
  * @retval uint8_t: SOFT_I2C_OK if successful
  */
uint8_t Soft_I2C_ReadBytes(Soft_I2C* i2c, uint8_t address, uint8_t reg,
                          uint8_t* data, uint16_t length);

/**
  * @brief  Write data without register address (for some devices)
  * @param  i2c: Pointer to Soft_I2C structure
  * @param  address: 7-bit I2C address (without R/W bit)
  * @param  data: Pointer to data buffer
  * @param  length: Number of bytes to write
  * @retval uint8_t: SOFT_I2C_OK if successful
  */
uint8_t Soft_I2C_WriteRaw(Soft_I2C* i2c, uint8_t address, uint8_t* data, uint16_t length);

/**
  * @brief  Read data without register address (for some devices)
  * @param  i2c: Pointer to Soft_I2C structure
  * @param  address: 7-bit I2C address (without R/W bit)
  * @param  data: Pointer to data buffer
  * @param  length: Number of bytes to read
  * @retval uint8_t: SOFT_I2C_OK if successful
  */
uint8_t Soft_I2C_ReadRaw(Soft_I2C* i2c, uint8_t address, uint8_t* data, uint16_t length);

/**
  * @brief  Scan I2C bus for devices
  * @param  i2c: Pointer to Soft_I2C structure
  * @param  start_addr: Starting address (7-bit, usually 0x08)
  * @param  end_addr: Ending address (7-bit, usually 0x77)
  * @param  found_addr: Array to store found addresses
  * @param  max_found: Maximum number of addresses to store
  * @retval uint8_t: Number of devices found
  */
uint8_t Soft_I2C_Scan(Soft_I2C* i2c, uint8_t start_addr, uint8_t end_addr,
                     uint8_t* found_addr, uint8_t max_found);

/**
  * @brief  Set I2C bus speed by adjusting delay
  * @param  i2c: Pointer to Soft_I2C structure
  * @param  delay_us: New delay in microseconds
  */
void Soft_I2C_SetSpeed(Soft_I2C* i2c, uint32_t delay_us);

/**
  * @brief  Get current I2C bus speed in kHz
  * @param  i2c: Pointer to Soft_I2C structure
  * @retval uint32_t: Bus speed in kHz
  */
uint32_t Soft_I2C_GetSpeed(Soft_I2C* i2c);

/**
  * @brief  Set SCL and SDA as input (high impedance)
  * @param  i2c: Pointer to Soft_I2C structure
  */
void Soft_I2C_BusRelease(Soft_I2C* i2c);

/**
  * @brief  Reset I2C bus (clock 9 times to clear stuck devices)
  * @param  i2c: Pointer to Soft_I2C structure
  */
void Soft_I2C_BusReset(Soft_I2C* i2c);

/* Convenience macros */
#define SOFT_I2C_WRITE_REG(i2c, addr, reg, val) Soft_I2C_WriteByte(i2c, addr, reg, val)
#define SOFT_I2C_READ_REG(i2c, addr, reg, buf) Soft_I2C_ReadByte(i2c, addr, reg, buf)
#define SOFT_I2C_CHECK_DEVICE(i2c, addr) Soft_I2C_IsDeviceReady(i2c, addr)

#ifdef __cplusplus
}
#endif

#endif /* __SOFT_I2C_H */