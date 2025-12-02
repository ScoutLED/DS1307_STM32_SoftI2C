/**
  ******************************************************************************
  * @file           : DS1307RTC_SoftI2C.c
  * @brief          : DS1307 Real-Time Clock Library for STM32C0 using Soft_I2C
  * @port           : Ported from Arduino DS1307RTC library by Michael Margolis
  * @modification   : Iwan Edogawa - ScoutLED
  * @date           : 2025
  * @license        : GNU Lesser General Public License v2.1
  ******************************************************************************
  */

#include "DS1307.h"
#include "Soft_I2C.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* Private variables ---------------------------------------------------------*/
static Soft_I2C *soft_i2c = NULL;
static bool rtc_exists = false;
static uint32_t last_read_time = 0;

// Month days (non-leap year)
static const uint8_t monthDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

/* Private function prototypes -----------------------------------------------*/
static bool I2C_WriteRegister(uint8_t reg, uint8_t value);
static bool I2C_ReadRegister(uint8_t reg, uint8_t *value);
static bool I2C_ReadRegisters(uint8_t start_reg, uint8_t *buffer, uint8_t count);
static bool I2C_WriteRegisters(uint8_t start_reg, uint8_t *buffer, uint8_t count);
static bool isLeapYear(uint16_t year);
static uint32_t daysTo1970(uint16_t year);
static uint8_t calculateDayOfWeek(uint16_t year, uint8_t month, uint8_t day);

/* Private functions ---------------------------------------------------------*/

/**
  * @brief  Write single register via Soft_I2C
  */
static bool I2C_WriteRegister(uint8_t reg, uint8_t value)
{
    if (soft_i2c == NULL) return false;
    
    uint8_t data[2] = {reg, value};
    
    if (Soft_I2C_WriteBytes(soft_i2c, DS1307_I2C_ADDR, reg, data, 2) != SOFT_I2C_OK) {
        return false;
    }
    
    return true;
}

/**
  * @brief  Read single register via Soft_I2C
  */
static bool I2C_ReadRegister(uint8_t reg, uint8_t *value)
{
    if (soft_i2c == NULL || value == NULL) return false;
    
    return (Soft_I2C_ReadByte(soft_i2c, DS1307_I2C_ADDR, reg, value) == SOFT_I2C_OK);
}

/**
  * @brief  Read multiple registers via Soft_I2C
  */
static bool I2C_ReadRegisters(uint8_t start_reg, uint8_t *buffer, uint8_t count)
{
    if (soft_i2c == NULL || buffer == NULL) return false;
    
    return (Soft_I2C_ReadBytes(soft_i2c, DS1307_I2C_ADDR, start_reg, buffer, count) == SOFT_I2C_OK);
}

/**
  * @brief  Write multiple registers via Soft_I2C
  */
static bool I2C_WriteRegisters(uint8_t start_reg, uint8_t *buffer, uint8_t count)
{
    if (soft_i2c == NULL || buffer == NULL) return false;
    
    return (Soft_I2C_WriteBytes(soft_i2c, DS1307_I2C_ADDR, start_reg, buffer, count) == SOFT_I2C_OK);
}

/**
  * @brief  Check if year is leap year
  */
static bool isLeapYear(uint16_t year)
{
    return ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0));
}

/**
  * @brief  Calculate days from 1970 to given year
  */
static uint32_t daysTo1970(uint16_t year)
{
    uint32_t days = 0;
    
    for (uint16_t y = EPOCH_YEAR; y < year; y++) {
        days += isLeapYear(y) ? 366 : 365;
    }
    
    return days;
}

/**
  * @brief  Calculate day of week using Zeller's Congruence
  */
static uint8_t calculateDayOfWeek(uint16_t year, uint8_t month, uint8_t day)
{
    if (month < 3) {
        month += 12;
        year--;
    }
    
    uint16_t century = year / 100;
    uint16_t year_of_century = year % 100;
    
    // Zeller's Congruence
    int h = (day + (13 * (month + 1)) / 5 + year_of_century + 
             year_of_century / 4 + century / 4 + 5 * century) % 7;
    
    // Convert to 1=Sunday, 2=Monday, ..., 7=Saturday
    return (h + 5) % 7 + 1;
}

/* Public functions ----------------------------------------------------------*/

/**
  * @brief  Initialize DS1307 RTC with Soft_I2C
  */
RTC_Status DS1307RTC_Init_SoftI2C(Soft_I2C *si2c)
{
    if (si2c == NULL) {
        return RTC_ERROR;
    }
    
    soft_i2c = si2c;
    
    // Check if device is connected
    if (Soft_I2C_IsDeviceReady(soft_i2c, DS1307_I2C_ADDR) != SOFT_I2C_OK) {
        rtc_exists = false;
        return RTC_NOT_CONNECTED;
    }
    
    rtc_exists = true;
    
    // Check if clock is running
    uint8_t seconds;
    if (!I2C_ReadRegister(0x00, &seconds)) {
        return RTC_I2C_ERROR;
    }
    
    if (seconds & 0x80) {
        // Clock is halted, start it
        seconds &= 0x7F; // Clear halt bit
        if (!I2C_WriteRegister(0x00, seconds)) {
            return RTC_I2C_ERROR;
        }
        // Small delay for clock to start
        HAL_Delay(10);
    }
    
    // Disable square wave output by default
    I2C_WriteRegister(0x07, 0x00);
    
    return RTC_OK;
}

/**
  * @brief  Initialize DS1307 RTC (legacy function for compatibility)
  */
RTC_Status DS1307RTC_Init(I2C_HandleTypeDef *hi2c)
{
    // This function is kept for compatibility
    // but requires Soft_I2C initialization first
    (void)hi2c; // Unused parameter
    
    if (soft_i2c == NULL) {
        return RTC_ERROR;
    }
    
    // Check if device is connected
    if (Soft_I2C_IsDeviceReady(soft_i2c, DS1307_I2C_ADDR) != SOFT_I2C_OK) {
        rtc_exists = false;
        return RTC_NOT_CONNECTED;
    }
    
    rtc_exists = true;
    return RTC_OK;
}

/**
  * @brief  Get current time as time_t
  */
uint32_t DS1307RTC_Get(void)
{
    tmElements_t tm;
    
    if (!DS1307RTC_Read(&tm)) {
        return 0;
    }
    
    return DS1307RTC_MakeTime(&tm);
}

/**
  * @brief  Set RTC time from time_t
  */
bool DS1307RTC_Set(uint32_t t)
{
    tmElements_t tm;
    DS1307RTC_BreakTime(t, &tm);
    return DS1307RTC_Write(&tm);
}

/**
  * @brief  Read raw time elements from RTC
  */
bool DS1307RTC_Read(tmElements_t *tm)
{
    if (tm == NULL) return false;
    if (!rtc_exists || soft_i2c == NULL) return false;
    
    uint8_t buffer[7];
    
    if (!I2C_ReadRegisters(0x00, buffer, 7)) {
        return false;
    }
    
    // Check if clock is halted
    if (buffer[0] & 0x80) {
        return false;
    }
    
    // Decode BCD values
    tm->Second = DS1307RTC_Bcd2Dec(buffer[0] & 0x7F);
    tm->Minute = DS1307RTC_Bcd2Dec(buffer[1] & 0x7F);
    tm->Hour = DS1307RTC_Bcd2Dec(buffer[2] & 0x3F); // 24-hour format
    tm->Wday = DS1307RTC_Bcd2Dec(buffer[3] & 0x07);
    tm->Day = DS1307RTC_Bcd2Dec(buffer[4] & 0x3F);
    tm->Month = DS1307RTC_Bcd2Dec(buffer[5] & 0x1F);
    
    // Year handling (DS1307 stores year as 00-99)
    uint8_t year_bcd = buffer[6];
    uint16_t year = DS1307RTC_Bcd2Dec(year_bcd);
    
    // Assume 21st century for years 00-99
    if (year < 100) {
        year += 2000;
    }
    tm->Year = year;
    
    // Calculate day of week if invalid
    if (tm->Wday < 1 || tm->Wday > 7) {
        tm->Wday = calculateDayOfWeek(tm->Year, tm->Month, tm->Day);
    }
    
    last_read_time = HAL_GetTick();
    
    return true;
}

/**
  * @brief  Write time elements to RTC
  */
bool DS1307RTC_Write(tmElements_t *tm)
{
    if (tm == NULL) return false;
    if (!rtc_exists || soft_i2c == NULL) return false;
    
    // Validate inputs
    if (tm->Second > 59 || tm->Minute > 59 || tm->Hour > 23 ||
        tm->Wday > 7 || tm->Wday < 1 ||
        tm->Day > 31 || tm->Day < 1 ||
        tm->Month > 12 || tm->Month < 1 ||
        tm->Year < 2000 || tm->Year > 2099) {
        return false;
    }
    
    uint8_t buffer[7];
    
    // Convert to BCD and prepare buffer
    buffer[0] = DS1307RTC_Dec2Bcd(tm->Second) & 0x7F; // Ensure clock is running
    buffer[1] = DS1307RTC_Dec2Bcd(tm->Minute);
    buffer[2] = DS1307RTC_Dec2Bcd(tm->Hour); // 24-hour format
    buffer[3] = DS1307RTC_Dec2Bcd(tm->Wday);
    buffer[4] = DS1307RTC_Dec2Bcd(tm->Day);
    buffer[5] = DS1307RTC_Dec2Bcd(tm->Month);
    
    // Year: convert to 00-99 format
    uint16_t year_2k = tm->Year - 2000;
    if (year_2k > 99) year_2k = 99;
    buffer[6] = DS1307RTC_Dec2Bcd(year_2k);
    
    // Write all registers at once (more efficient)
    if (!I2C_WriteRegisters(0x00, buffer, 7)) {
        return false;
    }
    
    return true;
}

/**
  * @brief  Check if RTC clock is running
  */
uint8_t DS1307RTC_IsRunning(void)
{
    if (!rtc_exists || soft_i2c == NULL) return 0;
    
    uint8_t seconds;
    if (!I2C_ReadRegister(0x00, &seconds)) {
        return 0;
    }
    
    return (seconds & 0x80) ? 0 : 1;
}

/**
  * @brief  Set calibration value
  */
bool DS1307RTC_SetCalibration(int8_t calValue)
{
    if (!rtc_exists || soft_i2c == NULL) return false;
    
    if (calValue < -31 || calValue > 31) {
        return false;
    }
    
    uint8_t calReg = (uint8_t)(abs(calValue) & 0x1F);
    
    if (calValue >= 0) {
        calReg |= 0x20; // S bit positive to speed up clock
    }
    
    return I2C_WriteRegister(0x07, calReg);
}

/**
  * @brief  Get calibration value
  */
int8_t DS1307RTC_GetCalibration(void)
{
    if (!rtc_exists || soft_i2c == NULL) return 0;
    
    uint8_t calReg;
    if (!I2C_ReadRegister(0x07, &calReg)) {
        return 0;
    }
    
    int8_t value = calReg & 0x1F;
    
    if (!(calReg & 0x20)) {
        value = -value; // S bit clear means negative value
    }
    
    return value;
}

/**
  * @brief  Check if RTC exists
  */
bool DS1307RTC_Exists(void)
{
    return rtc_exists;
}

/**
  * @brief  Get formatted time string
  */
bool DS1307RTC_GetTimeString(char *buffer)
{
    if (buffer == NULL) return false;
    
    tmElements_t tm;
    if (!DS1307RTC_Read(&tm)) {
        return false;
    }
    
    sprintf(buffer, "%02d:%02d:%02d", tm.Hour, tm.Minute, tm.Second);
    return true;
}

/**
  * @brief  Get formatted date string
  */
bool DS1307RTC_GetDateString(char *buffer)
{
    if (buffer == NULL) return false;
    
    tmElements_t tm;
    if (!DS1307RTC_Read(&tm)) {
        return false;
    }
    
    sprintf(buffer, "%02d/%02d/%04d", tm.Day, tm.Month, tm.Year);
    return true;
}

/**
  * @brief  Get day of week string
  */
bool DS1307RTC_GetDayString(uint8_t wday, char *buffer)
{
    if (buffer == NULL || wday < 1 || wday > 7) {
        return false;
    }
    
    const char *days[] = {
        "Sunday", "Monday", "Tuesday", "Wednesday",
        "Thursday", "Friday", "Saturday"
    };
    
    // strcpy(buffer, days[wday - 1]);
    strcpy(buffer, days[wday]);
    return true;
}

/**
  * @brief  Set RTC to compile time
  */
bool DS1307RTC_SetToCompileTime(void)
{
    tmElements_t tm = {0};
    
    // Parse __TIME__ "HH:MM:SS"
    if (strlen(__TIME__) >= 8) {
        tm.Hour = (__TIME__[0] - '0') * 10 + (__TIME__[1] - '0');
        tm.Minute = (__TIME__[3] - '0') * 10 + (__TIME__[4] - '0');
        tm.Second = (__TIME__[6] - '0') * 10 + (__TIME__[7] - '0');
    }
    
    // Parse __DATE__ "MMM DD YYYY"
    if (strlen(__DATE__) >= 11) {
        // Convert month string to number
        char month_str[4] = {0};
        strncpy(month_str, __DATE__, 3);
        
        if (strcmp(month_str, "Jan") == 0) tm.Month = 1;
        else if (strcmp(month_str, "Feb") == 0) tm.Month = 2;
        else if (strcmp(month_str, "Mar") == 0) tm.Month = 3;
        else if (strcmp(month_str, "Apr") == 0) tm.Month = 4;
        else if (strcmp(month_str, "May") == 0) tm.Month = 5;
        else if (strcmp(month_str, "Jun") == 0) tm.Month = 6;
        else if (strcmp(month_str, "Jul") == 0) tm.Month = 7;
        else if (strcmp(month_str, "Aug") == 0) tm.Month = 8;
        else if (strcmp(month_str, "Sep") == 0) tm.Month = 9;
        else if (strcmp(month_str, "Oct") == 0) tm.Month = 10;
        else if (strcmp(month_str, "Nov") == 0) tm.Month = 11;
        else if (strcmp(month_str, "Dec") == 0) tm.Month = 12;
        else tm.Month = 1;
        
        // Parse day
        if (__DATE__[4] == ' ') {
            tm.Day = __DATE__[5] - '0';
        } else {
            tm.Day = (__DATE__[4] - '0') * 10 + (__DATE__[5] - '0');
        }
        
        // Parse year (assume 4-digit year)
        tm.Year = (__DATE__[7] - '0') * 1000 + (__DATE__[8] - '0') * 100 +
                  (__DATE__[9] - '0') * 10 + (__DATE__[10] - '0');
    } else {
        // Default values if compile macros not available
        tm.Hour = 12;
        tm.Minute = 0;
        tm.Second = 0;
        tm.Day = 1;
        tm.Month = 1;
        tm.Year = 2024;
    }
    
    // Calculate day of week
    tm.Wday = calculateDayOfWeek(tm.Year, tm.Month, tm.Day);
    
    return DS1307RTC_Write(&tm);
}

/**
  * @brief  Convert time elements to time_t
  */
uint32_t DS1307RTC_MakeTime(tmElements_t *tm)
{
    if (tm == NULL) return 0;
    
    uint32_t seconds = 0;
    
    // Calculate seconds from years
    for (uint16_t y = EPOCH_YEAR; y < tm->Year; y++) {
        seconds += isLeapYear(y) ? 31622400UL : 31536000UL; // Leap year or not
    }
    
    // Add seconds from months
    for (uint8_t i = 0; i < tm->Month - 1; i++) {
        seconds += monthDays[i] * 86400UL;
        if (i == 1 && isLeapYear(tm->Year)) { // February in leap year
            seconds += 86400UL;
        }
    }
    
    // Add seconds from days (day is 1-based)
    seconds += (tm->Day - 1) * 86400UL;
    
    // Add seconds from time of day
    seconds += tm->Hour * 3600UL;
    seconds += tm->Minute * 60UL;
    seconds += tm->Second;
    
    return seconds;
}

/**
  * @brief  Convert time_t to time elements
  */
void DS1307RTC_BreakTime(uint32_t timeInput, tmElements_t *tm)
{
    if (tm == NULL) return;
    
    uint32_t time = timeInput;
    
    // Calculate year
    tm->Year = EPOCH_YEAR;
    while (1) {
        uint32_t secondsInYear = isLeapYear(tm->Year) ? 31622400UL : 31536000UL;
        if (time < secondsInYear) break;
        time -= secondsInYear;
        tm->Year++;
    }
    
    // Calculate month
    tm->Month = 1;
    while (1) {
        uint8_t daysInMonth = monthDays[tm->Month - 1];
        if (tm->Month == 2 && isLeapYear(tm->Year)) {
            daysInMonth = 29;
        }
        
        uint32_t secondsInMonth = daysInMonth * 86400UL;
        if (time < secondsInMonth) break;
        time -= secondsInMonth;
        tm->Month++;
    }
    
    // Calculate day
    tm->Day = (time / 86400UL) + 1;
    time %= 86400UL;
    
    // Calculate hour
    tm->Hour = time / 3600UL;
    time %= 3600UL;
    
    // Calculate minute
    tm->Minute = time / 60UL;
    time %= 60UL;
    
    // Calculate second
    tm->Second = time;
    
    // Calculate day of week
    tm->Wday = calculateDayOfWeek(tm->Year, tm->Month, tm->Day);
}

/**
  * @brief  Convert decimal to BCD
  */
uint8_t DS1307RTC_Dec2Bcd(uint8_t num)
{
    return ((num / 10) << 4) | (num % 10);
}

/**
  * @brief  Convert BCD to decimal
  */
uint8_t DS1307RTC_Bcd2Dec(uint8_t num)
{
    return ((num >> 4) * 10) + (num & 0x0F);
}

/**
  * @brief  Convert year to Y2K format (00-99)
  */
uint16_t DS1307RTC_TmYearToY2k(uint16_t year)
{
    if (year >= 2000) {
        return year - 2000;
    }
    return year;
}

/**
  * @brief  Convert Y2K format to full year
  */
uint16_t DS1307RTC_Y2kYearToTm(uint16_t y2kYear)
{
    if (y2kYear < 100) {
        return 2000 + y2kYear;
    }
    return y2kYear;
}

/**
  * @brief  Test DS1307 communication
  */
bool DS1307RTC_TestCommunication(void)
{
    if (!rtc_exists || soft_i2c == NULL) return false;
    
    uint8_t test_byte;
    if (I2C_ReadRegister(0x00, &test_byte)) {
        printf("DS1307 Communication Test: OK (0x%02X)\n", test_byte);
        return true;
    }
    
    printf("DS1307 Communication Test: FAILED\n");
    return false;
}

/**
  * @brief  Set time using individual parameters
  */
bool DS1307RTC_SetTime(uint8_t hour, uint8_t minute, uint8_t second,
                      uint8_t day, uint8_t month, uint16_t year,
                      uint8_t dayOfWeek)
{
    tmElements_t tm;
    
    tm.Hour = hour;
    tm.Minute = minute;
    tm.Second = second;
    tm.Day = day;
    tm.Month = month;
    tm.Year = year;
    tm.Wday = (dayOfWeek >= 1 && dayOfWeek <= 7) ? dayOfWeek : 
              calculateDayOfWeek(year, month, day);
    
    return DS1307RTC_Write(&tm);
}