/**
  ******************************************************************************
  * @file           : DS1307RTC.h
  * @brief          : DS1307 Real-Time Clock Library for STM32C0
  * @port           : Ported from Arduino DS1307RTC library by Michael Margolis
  * @modification   : Iwan Edogawa - ScoutLED
  * @date           : 2024
  * @license        : GNU Lesser General Public License v2.1
  ******************************************************************************
  */

#ifndef __DS1307RTC_H
#define __DS1307RTC_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include "stm32c0xx_hal.h"
#include "Soft_I2C.h"

/* Public defines ------------------------------------------------------------*/
#define DS1307_I2C_ADDR      0x68    // DS1307 I2C Address (7-bit)

// Time constants
#define EPOCH_YEAR           1970
#define SECONDS_PER_MINUTE   60
#define SECONDS_PER_HOUR     3600
#define SECONDS_PER_DAY      86400
#define SECONDS_PER_YEAR     31536000    // Non-leap year
#define SECONDS_PER_LEAP_YEAR 31622400   // Leap year

/* Public types --------------------------------------------------------------*/

// Time elements structure (compatible with Arduino Time library)
typedef struct {
    uint8_t Second;     // 0-59
    uint8_t Minute;     // 0-59
    uint8_t Hour;       // 0-23 (24-hour format)
    uint8_t Wday;       // Day of week, 1 = Sunday, 7 = Saturday
    uint8_t Day;        // Day of month, 1-31
    uint8_t Month;      // Month, 1-12
    uint16_t Year;      // Full year (e.g., 2024)
} tmElements_t;

// RTC status
typedef enum {
    RTC_OK = 0,
    RTC_ERROR,
    RTC_NOT_CONNECTED,
    RTC_CLOCK_HALTED,
    RTC_I2C_ERROR
} RTC_Status;

/* Public function prototypes ------------------------------------------------*/

// Initialization functions
RTC_Status DS1307RTC_Init_SoftI2C(Soft_I2C *si2c);
RTC_Status DS1307RTC_Init(I2C_HandleTypeDef *hi2c); // Legacy for compatibility

// Core time functions
uint32_t DS1307RTC_Get(void);
bool DS1307RTC_Set(uint32_t t);
bool DS1307RTC_Read(tmElements_t *tm);
bool DS1307RTC_Write(tmElements_t *tm);

// Utility functions
uint8_t DS1307RTC_IsRunning(void);
bool DS1307RTC_SetCalibration(int8_t calValue);
int8_t DS1307RTC_GetCalibration(void);
bool DS1307RTC_Exists(void);

// String functions
bool DS1307RTC_GetTimeString(char *buffer);
bool DS1307RTC_GetDateString(char *buffer);
bool DS1307RTC_GetDayString(uint8_t wday, char *buffer);

// Time setting functions
bool DS1307RTC_SetToCompileTime(void);
bool DS1307RTC_SetTime(uint8_t hour, uint8_t minute, uint8_t second,
                      uint8_t day, uint8_t month, uint16_t year,
                      uint8_t dayOfWeek);

// Conversion functions
uint32_t DS1307RTC_MakeTime(tmElements_t *tm);
void DS1307RTC_BreakTime(uint32_t time, tmElements_t *tm);
uint8_t DS1307RTC_Dec2Bcd(uint8_t num);
uint8_t DS1307RTC_Bcd2Dec(uint8_t num);
uint16_t DS1307RTC_TmYearToY2k(uint16_t year);
uint16_t DS1307RTC_Y2kYearToTm(uint16_t y2kYear);

// Test function
bool DS1307RTC_TestCommunication(void);

/* Convenience macros */
#define DS1307RTC_SET_FULL_TIME(h, m, s, d, mo, y, wd) \
    DS1307RTC_SetTime(h, m, s, d, mo, y, wd)

#define DS1307RTC_GET_TIME_STRING(buf) DS1307RTC_GetTimeString(buf)
#define DS1307RTC_GET_DATE_STRING(buf) DS1307RTC_GetDateString(buf)

#ifdef __cplusplus
}
#endif

#endif /* __DS1307RTC_H */