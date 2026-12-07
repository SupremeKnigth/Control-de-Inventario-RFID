#include "rtc.h"

extern I2C_HandleTypeDef hi2c1;


/* ==============================
   CONVERSIÓN BCD
   ============================== */

static uint8_t RTC_BcdToDec(uint8_t value)
{
    return ((value >> 4) * 10) + (value & 0x0F);
}


static uint8_t RTC_DecToBcd(uint8_t value)
{
    return ((value / 10) << 4) | (value % 10);
}


/* ==============================
   INICIALIZACIÓN
   ============================== */

void RTC_Init(void)
{
    /* Por ahora no necesita configuración especial */
}


/* ==============================
   COMPROBAR CONEXIÓN
   ============================== */

uint8_t RTC_IsConnected(void)
{
    if (HAL_I2C_IsDeviceReady(
            &hi2c1,
            DS3231_ADDRESS,
            3,
            100) == HAL_OK)
    {
        return 1;
    }

    return 0;
}


/* ==============================
   LEER FECHA Y HORA
   ============================== */

HAL_StatusTypeDef RTC_GetDateTime(RTC_DateTime *dt)
{
    uint8_t data[7];

    if (HAL_I2C_Mem_Read(
            &hi2c1,
            DS3231_ADDRESS,
            0x00,
            I2C_MEMADD_SIZE_8BIT,
            data,
            7,
            100) != HAL_OK)
    {
        return HAL_ERROR;
    }


    dt->seconds = RTC_BcdToDec(data[0] & 0x7F);
    dt->minutes = RTC_BcdToDec(data[1] & 0x7F);

    /* Trabajaremos en formato 24 horas */
    dt->hours = RTC_BcdToDec(data[2] & 0x3F);

    dt->day = RTC_BcdToDec(data[3] & 0x07);
    dt->date = RTC_BcdToDec(data[4] & 0x3F);
    dt->month = RTC_BcdToDec(data[5] & 0x1F);
    dt->year = RTC_BcdToDec(data[6]);

    return HAL_OK;
}


/* ==============================
   CONFIGURAR FECHA Y HORA
   ============================== */

HAL_StatusTypeDef RTC_SetDateTime(RTC_DateTime *dt)
{
    uint8_t data[7];

    data[0] = RTC_DecToBcd(dt->seconds);
    data[1] = RTC_DecToBcd(dt->minutes);
    data[2] = RTC_DecToBcd(dt->hours);

    data[3] = RTC_DecToBcd(dt->day);
    data[4] = RTC_DecToBcd(dt->date);
    data[5] = RTC_DecToBcd(dt->month);
    data[6] = RTC_DecToBcd(dt->year);


    return HAL_I2C_Mem_Write(
        &hi2c1,
        DS3231_ADDRESS,
        0x00,
        I2C_MEMADD_SIZE_8BIT,
        data,
        7,
        100
    );
}
