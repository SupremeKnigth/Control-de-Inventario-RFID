#include "lcd.h"


/* =========================================================
   ENVIAR 4 BITS A LA LCD
   ========================================================= */

static void LCD_Send4Bits(uint8_t data)
{
    HAL_GPIO_WritePin(
        LCD_D4_GPIO_Port,
        LCD_D4_Pin,
        (data & 0x01) ? GPIO_PIN_SET : GPIO_PIN_RESET
    );

    HAL_GPIO_WritePin(
        LCD_D5_GPIO_Port,
        LCD_D5_Pin,
        (data & 0x02) ? GPIO_PIN_SET : GPIO_PIN_RESET
    );

    HAL_GPIO_WritePin(
        LCD_D6_GPIO_Port,
        LCD_D6_Pin,
        (data & 0x04) ? GPIO_PIN_SET : GPIO_PIN_RESET
    );

    HAL_GPIO_WritePin(
        LCD_D7_GPIO_Port,
        LCD_D7_Pin,
        (data & 0x08) ? GPIO_PIN_SET : GPIO_PIN_RESET
    );
}


/* =========================================================
   PULSO ENABLE
   ========================================================= */

static void LCD_EnablePulse(void)
{
    HAL_GPIO_WritePin(
        LCD_EN_GPIO_Port,
        LCD_EN_Pin,
        GPIO_PIN_SET
    );

    HAL_Delay(1);

    HAL_GPIO_WritePin(
        LCD_EN_GPIO_Port,
        LCD_EN_Pin,
        GPIO_PIN_RESET
    );

    HAL_Delay(1);
}


/* =========================================================
   ENVIAR COMANDO
   ========================================================= */

void LCD_SendCommand(uint8_t command)
{
    /* RS = 0 -> comando */
    HAL_GPIO_WritePin(
        LCD_RS_GPIO_Port,
        LCD_RS_Pin,
        GPIO_PIN_RESET
    );


    /* Parte alta */
    LCD_Send4Bits(command >> 4);
    LCD_EnablePulse();


    /* Parte baja */
    LCD_Send4Bits(command & 0x0F);
    LCD_EnablePulse();


    HAL_Delay(2);
}


/* =========================================================
   ENVIAR CARACTER
   ========================================================= */

void LCD_SendData(uint8_t data)
{
    /* RS = 1 -> datos */
    HAL_GPIO_WritePin(
        LCD_RS_GPIO_Port,
        LCD_RS_Pin,
        GPIO_PIN_SET
    );


    /* Parte alta */
    LCD_Send4Bits(data >> 4);
    LCD_EnablePulse();


    /* Parte baja */
    LCD_Send4Bits(data & 0x0F);
    LCD_EnablePulse();


    HAL_Delay(1);
}


/* =========================================================
   ENVIAR TEXTO
   ========================================================= */

void LCD_SendString(const char *str)
{
    while (*str)
    {
        LCD_SendData((uint8_t)*str);
        str++;
    }
}


/* =========================================================
   LIMPIAR LCD
   ========================================================= */

void LCD_Clear(void)
{
    LCD_SendCommand(0x01);

    HAL_Delay(2);
}


/* =========================================================
   POSICIONAR CURSOR
   ========================================================= */

void LCD_SetCursor(uint8_t row, uint8_t col)
{
    uint8_t address;

    if (row == 0)
    {
        address = 0x80 + col;
    }
    else
    {
        address = 0xC0 + col;
    }

    LCD_SendCommand(address);
}


/* =========================================================
   INICIALIZACIÓN LCD 16x2
   MODO 4 BITS
   ========================================================= */

void LCD_Init(void)
{
    /*
     * Esperar a que la LCD termine
     * su encendido interno.
     */
    HAL_Delay(50);


    /* RS = 0 */
    HAL_GPIO_WritePin(
        LCD_RS_GPIO_Port,
        LCD_RS_Pin,
        GPIO_PIN_RESET
    );


    /*
     * Secuencia especial de inicialización
     * del HD44780.
     */

    LCD_Send4Bits(0x03);
    LCD_EnablePulse();

    HAL_Delay(5);


    LCD_Send4Bits(0x03);
    LCD_EnablePulse();

    HAL_Delay(5);


    LCD_Send4Bits(0x03);
    LCD_EnablePulse();

    HAL_Delay(1);


    /*
     * Entrar en modo 4 bits
     */
    LCD_Send4Bits(0x02);
    LCD_EnablePulse();


    /*
     * 4 bits
     * 2 líneas
     * matriz 5x8
     */
    LCD_SendCommand(0x28);


    /*
     * Display encendido
     * Cursor apagado
     * Parpadeo apagado
     */
    LCD_SendCommand(0x0C);


    /*
     * Incrementar cursor
     * sin desplazar pantalla
     */
    LCD_SendCommand(0x06);


    /*
     * Limpiar pantalla
     */
    LCD_Clear();
}
