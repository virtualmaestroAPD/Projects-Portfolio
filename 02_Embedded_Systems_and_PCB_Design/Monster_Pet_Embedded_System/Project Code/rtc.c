#include "rtc.h"
#include "stm32f4xx.h"
#include "i2c.h"

#define DS3231_ADDR  0x68u

/* --------- BCD helpers ---------- */
static uint8_t bin2bcd(uint8_t v)
{
    return (uint8_t)(((v / 10u) << 4) | (v % 10u));
}

static uint8_t bcd2bin(uint8_t v)
{
    return (uint8_t)(((v >> 4) * 10u) + (v & 0x0Fu));
}

void RTC_Init(void)
{
    /* Nothing special required for DS3231 here.
       Just make sure I2C1 is already initialized. */
}

/* ---- Time ---- */
int RTC_GetTime(uint8_t *h, uint8_t *m, uint8_t *s)
{
    uint8_t r;

    if (!h || !m || !s) return -1;

    if (I2C1_ReadReg(DS3231_ADDR, 0x00u, &r) != 0) return -1;  // seconds
    *s = bcd2bin((uint8_t)(r & 0x7Fu));

    if (I2C1_ReadReg(DS3231_ADDR, 0x01u, &r) != 0) return -1;  // minutes
    *m = bcd2bin((uint8_t)(r & 0x7Fu));

    if (I2C1_ReadReg(DS3231_ADDR, 0x02u, &r) != 0) return -1;  // hours
    *h = bcd2bin((uint8_t)(r & 0x3Fu));   // 24-hour

    return 0;
}

int RTC_SetTime(uint8_t h, uint8_t m, uint8_t s)
{
    if (h > 23u || m > 59u || s > 59u) return -1;

    if (I2C1_WriteReg(DS3231_ADDR, 0x00u, bin2bcd(s)) != 0) return -1;
    if (I2C1_WriteReg(DS3231_ADDR, 0x01u, bin2bcd(m)) != 0) return -1;
    if (I2C1_WriteReg(DS3231_ADDR, 0x02u, bin2bcd(h)) != 0) return -1;

    return 0;
}

/* ---- Date ---- */
int RTC_GetDate(uint8_t *day, uint8_t *month, uint8_t *year)
{
    uint8_t r;

    if (!day || !month || !year) return -1;

    /* Date (day of month) at 0x04 */
    if (I2C1_ReadReg(DS3231_ADDR, 0x04u, &r) != 0) return -1;
    *day = bcd2bin((uint8_t)(r & 0x3Fu));

    /* Month at 0x05 (bit7 = century) */
    if (I2C1_ReadReg(DS3231_ADDR, 0x05u, &r) != 0) return -1;
    *month = bcd2bin((uint8_t)(r & 0x1Fu));

    /* Year at 0x06 (0–99) */
    if (I2C1_ReadReg(DS3231_ADDR, 0x06u, &r) != 0) return -1;
    *year = bcd2bin(r);

    return 0;
}

int RTC_SetDate(uint8_t day, uint8_t month, uint8_t year)
{
    if (day   < 1u || day   > 31u) return -1;
    if (month < 1u || month > 12u) return -1;
    /* year 0–99 is fine */

    if (I2C1_WriteReg(DS3231_ADDR, 0x04u, bin2bcd(day))   != 0) return -1;
    if (I2C1_WriteReg(DS3231_ADDR, 0x05u, bin2bcd(month)) != 0) return -1;
    if (I2C1_WriteReg(DS3231_ADDR, 0x06u, bin2bcd(year))  != 0) return -1;

    return 0;
}
