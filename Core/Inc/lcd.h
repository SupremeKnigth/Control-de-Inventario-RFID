#ifndef INC_LCD_H_
#define INC_LCD_H_

#include "main.h"

void LCD_Init(void);

void LCD_Clear(void);

void LCD_SetCursor(uint8_t row, uint8_t col);

void LCD_SendCommand(uint8_t command);

void LCD_SendData(uint8_t data);

void LCD_SendString(const char *str);

#endif /* INC_LCD_H_ */
