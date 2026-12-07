#ifndef INC_RTC_H_
#define INC_RTC_H_

#include "main.h"

#define DS3231_ADDRESS (0x68 << 1)

typedef struct
{
    uint8_t seconds;
    uint8_t minutes;
    uint8_t hours;

    uint8_t day;
    uint8_t date;
    uint8_t month;
    uint8_t year;

} RTC_DateTime;


/* Inicialización */
void RTC_Init(void);

/* Leer fecha y hora */
HAL_StatusTypeDef RTC_GetDateTime(RTC_DateTime *dt);

/* Establecer fecha y hora */
HAL_StatusTypeDef RTC_SetDateTime(RTC_DateTime *dt);

/* Comprobar si el DS3231 responde */
uint8_t RTC_IsConnected(void);

#endif /* INC_RTC_H_ */
