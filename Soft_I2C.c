/**
  ******************************************************************************
  * @file           : Soft_I2C.c
  * @brief          : Software I2C Master Library for STM32C0
  * @author         : Iwan Edogawa - ScoutLED
  * @date           : 2025
  * @target         : STM32C0 series (bit-bang I2C)
  ******************************************************************************
  */

#include "Soft_I2C.h"
#include <string.h>

/* Private function prototypes -----------------------------------------------*/
static void Soft_I2C_Delay(Soft_I2C* i2c);
static void Soft_I2C_Start(Soft_I2C* i2c);
static void Soft_I2C_Stop(Soft_I2C* i2c);
static uint8_t Soft_I2C_WriteByteRaw(Soft_I2C* i2c, uint8_t data);
static uint8_t Soft_I2C_ReadByteRaw(Soft_I2C* i2c, uint8_t ack);
static void Soft_I2C_SDA_Input(Soft_I2C* i2c);
static void Soft_I2C_SDA_Output(Soft_I2C* i2c);
static void Soft_I2C_SCL_High(Soft_I2C* i2c);
static void Soft_I2C_SCL_Low(Soft_I2C* i2c);
static void Soft_I2C_SDA_High(Soft_I2C* i2c);
static void Soft_I2C_SDA_Low(Soft_I2C* i2c);
static uint8_t Soft_I2C_SDA_Read(Soft_I2C* i2c);

/* Private functions ---------------------------------------------------------*/

/**
  * @brief  Microsecond delay for bit timing
  */
static void Soft_I2C_Delay(Soft_I2C* i2c)
{
    if (i2c->delay_us == 0) return;
    
    // Simple delay loop
    // Adjust based on your system clock
    volatile uint32_t count = i2c->delay_us * (SystemCoreClock / 1000000) / 30;
    while(count--) {
        __NOP();
    }
}

/**
  * @brief  Set SDA as input (with pull-up)
  */
static void Soft_I2C_SDA_Input(Soft_I2C* i2c)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = i2c->sda_pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(i2c->sda_port, &GPIO_InitStruct);
}

/**
  * @brief  Set SDA as output
  */
static void Soft_I2C_SDA_Output(Soft_I2C* i2c)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = i2c->sda_pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(i2c->sda_port, &GPIO_InitStruct);
}

/**
  * @brief  Set SCL high
  */
static void Soft_I2C_SCL_High(Soft_I2C* i2c)
{
    // Set as input with pull-up (open-drain emulation)
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = i2c->scl_pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(i2c->scl_port, &GPIO_InitStruct);
    
    // Ensure line is high
    HAL_GPIO_WritePin(i2c->scl_port, i2c->scl_pin, GPIO_PIN_SET);
}

/**
  * @brief  Set SCL low
  */
static void Soft_I2C_SCL_Low(Soft_I2C* i2c)
{
    // Set as output low
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = i2c->scl_pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(i2c->scl_port, &GPIO_InitStruct);
    
    HAL_GPIO_WritePin(i2c->scl_port, i2c->scl_pin, GPIO_PIN_RESET);
}

/**
  * @brief  Set SDA high
  */
static void Soft_I2C_SDA_High(Soft_I2C* i2c)
{
    // For open-drain, set as input with pull-up
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = i2c->sda_pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(i2c->sda_port, &GPIO_InitStruct);
    
    HAL_GPIO_WritePin(i2c->sda_port, i2c->sda_pin, GPIO_PIN_SET);
}

/**
  * @brief  Set SDA low
  */
static void Soft_I2C_SDA_Low(Soft_I2C* i2c)
{
    // Set as output low
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = i2c->sda_pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(i2c->sda_port, &GPIO_InitStruct);
    
    HAL_GPIO_WritePin(i2c->sda_port, i2c->sda_pin, GPIO_PIN_RESET);
}

/**
  * @brief  Read SDA pin state
  */
static uint8_t Soft_I2C_SDA_Read(Soft_I2C* i2c)
{
    return HAL_GPIO_ReadPin(i2c->sda_port, i2c->sda_pin);
}

/**
  * @brief  Generate I2C start condition
  */
static void Soft_I2C_Start(Soft_I2C* i2c)
{
    // SDA high, SCL high
    Soft_I2C_SDA_High(i2c);
    Soft_I2C_SCL_High(i2c);
    Soft_I2C_Delay(i2c);
    
    // SDA low while SCL high
    Soft_I2C_SDA_Low(i2c);
    Soft_I2C_Delay(i2c);
    
    // SCL low
    Soft_I2C_SCL_Low(i2c);
    Soft_I2C_Delay(i2c);
}

/**
  * @brief  Generate I2C stop condition
  */
static void Soft_I2C_Stop(Soft_I2C* i2c)
{
    // SDA low, SCL low
    Soft_I2C_SDA_Low(i2c);
    Soft_I2C_SCL_Low(i2c);
    Soft_I2C_Delay(i2c);
    
    // SCL high
    Soft_I2C_SCL_High(i2c);
    Soft_I2C_Delay(i2c);
    
    // SDA high while SCL high
    Soft_I2C_SDA_High(i2c);
    Soft_I2C_Delay(i2c);
}

/**
  * @brief  Write single byte (raw, no start/stop)
  */
static uint8_t Soft_I2C_WriteByteRaw(Soft_I2C* i2c, uint8_t data)
{
    uint8_t ack;
    
    // Send 8 bits, MSB first
    for (uint8_t i = 0; i < 8; i++) {
        if (data & 0x80) {
            Soft_I2C_SDA_High(i2c);
        } else {
            Soft_I2C_SDA_Low(i2c);
        }
        Soft_I2C_Delay(i2c);
        
        // Clock high
        Soft_I2C_SCL_High(i2c);
        Soft_I2C_Delay(i2c);
        
        // Clock low
        Soft_I2C_SCL_Low(i2c);
        Soft_I2C_Delay(i2c);
        
        data <<= 1;
    }
    
    // Release SDA for ACK
    Soft_I2C_SDA_High(i2c);
    Soft_I2C_Delay(i2c);
    
    // Clock for ACK
    Soft_I2C_SCL_High(i2c);
    Soft_I2C_Delay(i2c);
    
    // Read ACK
    ack = Soft_I2C_SDA_Read(i2c);
    
    // Clock low
    Soft_I2C_SCL_Low(i2c);
    Soft_I2C_Delay(i2c);
    
    return (ack == 0) ? SOFT_I2C_OK : SOFT_I2C_NACK;
}

/**
  * @brief  Read single byte (raw, no start/stop)
  */
static uint8_t Soft_I2C_ReadByteRaw(Soft_I2C* i2c, uint8_t ack)
{
    uint8_t data = 0;
    
    // Set SDA as input
    Soft_I2C_SDA_Input(i2c);
    
    // Read 8 bits, MSB first
    for (uint8_t i = 0; i < 8; i++) {
        data <<= 1;
        
        // Clock high
        Soft_I2C_SCL_High(i2c);
        Soft_I2C_Delay(i2c);
        
        // Read bit
        if (Soft_I2C_SDA_Read(i2c)) {
            data |= 0x01;
        }
        
        // Clock low
        Soft_I2C_SCL_Low(i2c);
        Soft_I2C_Delay(i2c);
    }
    
    // Send ACK/NACK
    Soft_I2C_SDA_Output(i2c);
    if (ack) {
        Soft_I2C_SDA_Low(i2c); // ACK
    } else {
        Soft_I2C_SDA_High(i2c); // NACK
    }
    Soft_I2C_Delay(i2c);
    
    // Clock for ACK/NACK
    Soft_I2C_SCL_High(i2c);
    Soft_I2C_Delay(i2c);
    Soft_I2C_SCL_Low(i2c);
    Soft_I2C_Delay(i2c);
    
    // Release SDA
    Soft_I2C_SDA_High(i2c);
    
    return data;
}

/* Public functions ----------------------------------------------------------*/

/**
  * @brief  Initialize software I2C interface
  */
uint8_t Soft_I2C_Init(Soft_I2C* i2c, 
                     GPIO_TypeDef* scl_port, uint16_t scl_pin,
                     GPIO_TypeDef* sda_port, uint16_t sda_pin,
                     uint32_t delay_us, uint32_t timeout_ms)
{
    if (i2c == NULL) {
        return SOFT_I2C_ERROR;
    }
    
    // Initialize structure
    i2c->scl_port = scl_port;
    i2c->scl_pin = scl_pin;
    i2c->sda_port = sda_port;
    i2c->sda_pin = sda_pin;
    i2c->delay_us = delay_us;
    i2c->timeout_ms = timeout_ms;
    
    // Enable GPIO clocks
    if (scl_port == GPIOA) __HAL_RCC_GPIOA_CLK_ENABLE();
    else if (scl_port == GPIOB) __HAL_RCC_GPIOB_CLK_ENABLE();
    else if (scl_port == GPIOC) __HAL_RCC_GPIOC_CLK_ENABLE();
    else if (scl_port == GPIOD) __HAL_RCC_GPIOD_CLK_ENABLE();
    
    if (sda_port == GPIOA) __HAL_RCC_GPIOA_CLK_ENABLE();
    else if (sda_port == GPIOB) __HAL_RCC_GPIOB_CLK_ENABLE();
    else if (sda_port == GPIOC) __HAL_RCC_GPIOC_CLK_ENABLE();
    else if (sda_port == GPIOD) __HAL_RCC_GPIOD_CLK_ENABLE();
    
    // Set both lines as input with pull-up (idle state)
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    GPIO_InitStruct.Pin = scl_pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(scl_port, &GPIO_InitStruct);
    
    GPIO_InitStruct.Pin = sda_pin;
    HAL_GPIO_Init(sda_port, &GPIO_InitStruct);
    
    // Ensure lines are high
    HAL_GPIO_WritePin(scl_port, scl_pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(sda_port, sda_pin, GPIO_PIN_SET);
    
    // Reset bus to clear any stuck devices
    Soft_I2C_BusReset(i2c);
    
    i2c->initialized = 1;
    
    return SOFT_I2C_OK;
}

/**
  * @brief  Initialize with default parameters
  */
uint8_t Soft_I2C_Init_Default(Soft_I2C* i2c,
                             GPIO_TypeDef* scl_port, uint16_t scl_pin,
                             GPIO_TypeDef* sda_port, uint16_t sda_pin)
{
    return Soft_I2C_Init(i2c, scl_port, scl_pin, sda_port, sda_pin,
                        SOFT_I2C_DEFAULT_DELAY_US, SOFT_I2C_TIMEOUT_MS);
}

/**
  * @brief  Check if device is connected
  */
uint8_t Soft_I2C_IsDeviceReady(Soft_I2C* i2c, uint8_t address)
{
    if (i2c == NULL || !i2c->initialized) {
        return SOFT_I2C_ERROR;
    }
    
    Soft_I2C_Start(i2c);
    uint8_t result = Soft_I2C_WriteByteRaw(i2c, address << 1); // Write mode
    Soft_I2C_Stop(i2c);
    
    return (result == SOFT_I2C_OK) ? SOFT_I2C_OK : SOFT_I2C_NACK;
}

/**
  * @brief  Write single byte to register
  */
uint8_t Soft_I2C_WriteByte(Soft_I2C* i2c, uint8_t address, uint8_t reg, uint8_t data)
{
    if (i2c == NULL || !i2c->initialized) {
        return SOFT_I2C_ERROR;
    }
    
    uint8_t buffer[2] = {reg, data};
    return Soft_I2C_WriteBytes(i2c, address, reg, buffer, 2);
}

/**
  * @brief  Read single byte from register
  */
uint8_t Soft_I2C_ReadByte(Soft_I2C* i2c, uint8_t address, uint8_t reg, uint8_t* data)
{
    if (i2c == NULL || !i2c->initialized || data == NULL) {
        return SOFT_I2C_ERROR;
    }
    
    return Soft_I2C_ReadBytes(i2c, address, reg, data, 1);
}

/**
  * @brief  Write multiple bytes to register
  */
uint8_t Soft_I2C_WriteBytes(Soft_I2C* i2c, uint8_t address, uint8_t reg, 
                           uint8_t* data, uint16_t length)
{
    if (i2c == NULL || !i2c->initialized || data == NULL || length == 0) {
        return SOFT_I2C_ERROR;
    }
    
    Soft_I2C_Start(i2c);
    
    // Send address + write bit
    if (Soft_I2C_WriteByteRaw(i2c, address << 1) != SOFT_I2C_OK) {
        Soft_I2C_Stop(i2c);
        return SOFT_I2C_NACK;
    }
    
    // Send register address
    if (Soft_I2C_WriteByteRaw(i2c, reg) != SOFT_I2C_OK) {
        Soft_I2C_Stop(i2c);
        return SOFT_I2C_NACK;
    }
    
    // Send data bytes
    for (uint16_t i = 0; i < length; i++) {
        if (Soft_I2C_WriteByteRaw(i2c, data[i]) != SOFT_I2C_OK) {
            Soft_I2C_Stop(i2c);
            return SOFT_I2C_NACK;
        }
    }
    
    Soft_I2C_Stop(i2c);
    return SOFT_I2C_OK;
}

/**
  * @brief  Read multiple bytes from register
  */
uint8_t Soft_I2C_ReadBytes(Soft_I2C* i2c, uint8_t address, uint8_t reg,
                          uint8_t* data, uint16_t length)
{
    if (i2c == NULL || !i2c->initialized || data == NULL || length == 0) {
        return SOFT_I2C_ERROR;
    }
    
    // First write register address
    Soft_I2C_Start(i2c);
    
    // Send address + write bit
    if (Soft_I2C_WriteByteRaw(i2c, address << 1) != SOFT_I2C_OK) {
        Soft_I2C_Stop(i2c);
        return SOFT_I2C_NACK;
    }
    
    // Send register address
    if (Soft_I2C_WriteByteRaw(i2c, reg) != SOFT_I2C_OK) {
        Soft_I2C_Stop(i2c);
        return SOFT_I2C_NACK;
    }
    
    // Restart for read
    Soft_I2C_Stop(i2c);
    Soft_I2C_Start(i2c);
    
    // Send address + read bit
    if (Soft_I2C_WriteByteRaw(i2c, (address << 1) | 0x01) != SOFT_I2C_OK) {
        Soft_I2C_Stop(i2c);
        return SOFT_I2C_NACK;
    }
    
    // Read data bytes
    for (uint16_t i = 0; i < length; i++) {
        uint8_t ack = (i == (length - 1)) ? 0 : 1; // NACK on last byte
        data[i] = Soft_I2C_ReadByteRaw(i2c, ack);
    }
    
    Soft_I2C_Stop(i2c);
    return SOFT_I2C_OK;
}

/**
  * @brief  Write data without register address
  */
uint8_t Soft_I2C_WriteRaw(Soft_I2C* i2c, uint8_t address, uint8_t* data, uint16_t length)
{
    if (i2c == NULL || !i2c->initialized || data == NULL || length == 0) {
        return SOFT_I2C_ERROR;
    }
    
    Soft_I2C_Start(i2c);
    
    // Send address + write bit
    if (Soft_I2C_WriteByteRaw(i2c, address << 1) != SOFT_I2C_OK) {
        Soft_I2C_Stop(i2c);
        return SOFT_I2C_NACK;
    }
    
    // Send data bytes
    for (uint16_t i = 0; i < length; i++) {
        if (Soft_I2C_WriteByteRaw(i2c, data[i]) != SOFT_I2C_OK) {
            Soft_I2C_Stop(i2c);
            return SOFT_I2C_NACK;
        }
    }
    
    Soft_I2C_Stop(i2c);
    return SOFT_I2C_OK;
}

/**
  * @brief  Read data without register address
  */
uint8_t Soft_I2C_ReadRaw(Soft_I2C* i2c, uint8_t address, uint8_t* data, uint16_t length)
{
    if (i2c == NULL || !i2c->initialized || data == NULL || length == 0) {
        return SOFT_I2C_ERROR;
    }
    
    Soft_I2C_Start(i2c);
    
    // Send address + read bit
    if (Soft_I2C_WriteByteRaw(i2c, (address << 1) | 0x01) != SOFT_I2C_OK) {
        Soft_I2C_Stop(i2c);
        return SOFT_I2C_NACK;
    }
    
    // Read data bytes
    for (uint16_t i = 0; i < length; i++) {
        uint8_t ack = (i == (length - 1)) ? 0 : 1; // NACK on last byte
        data[i] = Soft_I2C_ReadByteRaw(i2c, ack);
    }
    
    Soft_I2C_Stop(i2c);
    return SOFT_I2C_OK;
}

/**
  * @brief  Scan I2C bus for devices
  */
uint8_t Soft_I2C_Scan(Soft_I2C* i2c, uint8_t start_addr, uint8_t end_addr,
                     uint8_t* found_addr, uint8_t max_found)
{
    if (i2c == NULL || !i2c->initialized || found_addr == NULL) {
        return 0;
    }
    
    uint8_t found = 0;
    
    for (uint8_t addr = start_addr; addr <= end_addr && found < max_found; addr++) {
        if (Soft_I2C_IsDeviceReady(i2c, addr) == SOFT_I2C_OK) {
            found_addr[found++] = addr;
        }
    }
    
    return found;
}

/**
  * @brief  Set I2C bus speed
  */
void Soft_I2C_SetSpeed(Soft_I2C* i2c, uint32_t delay_us)
{
    if (i2c == NULL) return;
    i2c->delay_us = delay_us;
}

/**
  * @brief  Get current I2C bus speed
  */
uint32_t Soft_I2C_GetSpeed(Soft_I2C* i2c)
{
    if (i2c == NULL || i2c->delay_us == 0) return 0;
    
    // Calculate kHz: 1/(delay * 10 * 2) * 1000
    // Each bit takes ~10 delays (account for setup/hold times)
    return 1000 / (i2c->delay_us * 20);
}

/**
  * @brief  Release I2C bus (set as inputs)
  */
void Soft_I2C_BusRelease(Soft_I2C* i2c)
{
    if (i2c == NULL || !i2c->initialized) return;
    
    Soft_I2C_SDA_Input(i2c);
    Soft_I2C_SCL_High(i2c);
}

/**
  * @brief  Reset I2C bus
  */
void Soft_I2C_BusReset(Soft_I2C* i2c)
{
    if (i2c == NULL || !i2c->initialized) return;
    
    // Set SDA as output
    Soft_I2C_SDA_Output(i2c);
    
    // Clock SCL 9 times with SDA high
    for (int i = 0; i < 9; i++) {
        Soft_I2C_SCL_High(i2c);
        Soft_I2C_Delay(i2c);
        Soft_I2C_SCL_Low(i2c);
        Soft_I2C_Delay(i2c);
    }
    
    // Generate stop condition
    Soft_I2C_Stop(i2c);
    
    // Release bus
    Soft_I2C_BusRelease(i2c);
}