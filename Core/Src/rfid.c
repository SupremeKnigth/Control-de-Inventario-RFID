#include "rfid.h"

extern SPI_HandleTypeDef hspi3;


/* =========================================================
   CONTROL CS
   ========================================================= */

static void RFID_Select(void)
{
    HAL_GPIO_WritePin(
        RFID_CS_GPIO_Port,
        RFID_CS_Pin,
        GPIO_PIN_RESET
    );
}


static void RFID_Unselect(void)
{
    HAL_GPIO_WritePin(
        RFID_CS_GPIO_Port,
        RFID_CS_Pin,
        GPIO_PIN_SET
    );
}


/* =========================================================
   ESCRITURA DE REGISTROS
   ========================================================= */

void RFID_WriteRegister(uint8_t reg, uint8_t value)
{
    uint8_t data[2];

    /*
     * Bit 7 = 0 -> escritura
     * Bits 6:1 = dirección
     * Bit 0 = 0
     */

    data[0] = (reg << 1) & 0x7E;
    data[1] = value;

    RFID_Select();

    HAL_SPI_Transmit(
        &hspi3,
        data,
        2,
        HAL_MAX_DELAY
    );

    RFID_Unselect();
}


/* =========================================================
   LECTURA DE REGISTROS
   ========================================================= */

uint8_t RFID_ReadRegister(uint8_t reg)
{
    uint8_t txData[2];
    uint8_t rxData[2];

    /*
     * Bit 7 = 1 -> lectura
     */

    txData[0] = ((reg << 1) & 0x7E) | 0x80;
    txData[1] = 0x00;

    RFID_Select();

    HAL_SPI_TransmitReceive(
        &hspi3,
        txData,
        rxData,
        2,
        HAL_MAX_DELAY
    );

    RFID_Unselect();

    return rxData[1];
}


/* =========================================================
   MANEJO DE BITS
   ========================================================= */

void RFID_SetBitMask(uint8_t reg, uint8_t mask)
{
    uint8_t value;

    value = RFID_ReadRegister(reg);

    RFID_WriteRegister(
        reg,
        value | mask
    );
}


void RFID_ClearBitMask(uint8_t reg, uint8_t mask)
{
    uint8_t value;

    value = RFID_ReadRegister(reg);

    RFID_WriteRegister(
        reg,
        value & (~mask)
    );
}


/* =========================================================
   COMUNICACIÓN CON TARJETA
   ========================================================= */

static uint8_t RFID_Transceive(
    uint8_t *sendData,
    uint8_t sendLength,
    uint8_t *backData,
    uint16_t *backBits)
{
    uint8_t irq;
    uint8_t error;
    uint8_t fifoLength;
    uint8_t lastBits;

    uint32_t timeout = 3000;

    uint8_t i;


    /* Detener cualquier comando anterior */
    RFID_WriteRegister(
        RFID_COMMAND_REG,
        RFID_CMD_IDLE
    );


    /* Limpiar interrupciones */
    RFID_WriteRegister(
        RFID_COM_IRQ_REG,
        0x7F
    );


    /* Vaciar FIFO */
    RFID_WriteRegister(
        RFID_FIFO_LEVEL_REG,
        0x80
    );


    /* Cargar datos en FIFO */
    for (i = 0; i < sendLength; i++)
    {
        RFID_WriteRegister(
            RFID_FIFO_DATA_REG,
            sendData[i]
        );
    }


    /* Ejecutar Transceive */
    RFID_WriteRegister(
        RFID_COMMAND_REG,
        RFID_CMD_TRANSCEIVE
    );


    /* StartSend = 1 */
    RFID_SetBitMask(
        RFID_BIT_FRAMING_REG,
        0x80
    );


    /* Esperar respuesta */
    do
    {
        irq = RFID_ReadRegister(
            RFID_COM_IRQ_REG
        );

        timeout--;

    }
    while (
        timeout &&
        !(irq & 0x30) &&
        !(irq & 0x01)
    );


    /* Detener StartSend */
    RFID_ClearBitMask(
        RFID_BIT_FRAMING_REG,
        0x80
    );


    /* Timeout */
    if (timeout == 0)
    {
        return RFID_ERROR;
    }


    /* TimerIRq = tarjeta no respondió */
    if (irq & 0x01)
    {
        return RFID_NOTAG;
    }


    /* Comprobar errores */
    error = RFID_ReadRegister(
        RFID_ERROR_REG
    );

    if (error & 0x1B)
    {
        return RFID_ERROR;
    }


    /* Cantidad de bytes recibidos */
    fifoLength = RFID_ReadRegister(
        RFID_FIFO_LEVEL_REG
    );


    /* Cantidad de bits válidos del último byte */
    lastBits = RFID_ReadRegister(
        RFID_CONTROL_REG
    ) & 0x07;


    if (lastBits)
    {
        *backBits =
            ((fifoLength - 1) * 8) +
            lastBits;
    }
    else
    {
        *backBits =
            fifoLength * 8;
    }


    /* Seguridad */
    if (fifoLength > 16)
    {
        fifoLength = 16;
    }


    /* Leer respuesta */
    for (i = 0; i < fifoLength; i++)
    {
        backData[i] =
            RFID_ReadRegister(
                RFID_FIFO_DATA_REG
            );
    }


    return RFID_OK;
}


/* =========================================================
   DETECTAR TARJETA
   ========================================================= */

uint8_t RFID_Request(uint8_t *atqa)
{
    uint8_t command;
    uint16_t backBits;

    command = RFID_PICC_REQA;


    /*
     * REQA utiliza una trama de 7 bits.
     */
    RFID_WriteRegister(
        RFID_BIT_FRAMING_REG,
        0x07
    );


    uint8_t status =
        RFID_Transceive(
            &command,
            1,
            atqa,
            &backBits
        );


    /* Restaurar comunicación por bytes completos */
    RFID_WriteRegister(
        RFID_BIT_FRAMING_REG,
        0x00
    );


    /*
     * ATQA debe tener 16 bits
     */
    if (
        status != RFID_OK ||
        backBits != 16
    )
    {
        return RFID_NOTAG;
    }


    return RFID_OK;
}


/* =========================================================
   ANTICOLISIÓN Y UID
   ========================================================= */

uint8_t RFID_Anticollision(uint8_t *uid)
{
    uint8_t buffer[5];

    uint8_t command[2];

    uint16_t backBits;

    uint8_t check;


    command[0] = RFID_PICC_ANTICOLL;
    command[1] = 0x20;


    RFID_WriteRegister(
        RFID_BIT_FRAMING_REG,
        0x00
    );


    uint8_t status =
        RFID_Transceive(
            command,
            2,
            buffer,
            &backBits
        );


    if (status != RFID_OK)
    {
        return RFID_ERROR;
    }


    /*
     * UID CL1:
     *
     * UID0
     * UID1
     * UID2
     * UID3
     * BCC
     */

    check =
        buffer[0] ^
        buffer[1] ^
        buffer[2] ^
        buffer[3];


    if (check != buffer[4])
    {
        return RFID_ERROR;
    }


    uid[0] = buffer[0];
    uid[1] = buffer[1];
    uid[2] = buffer[2];
    uid[3] = buffer[3];


    return RFID_OK;
}


/* =========================================================
   FUNCIÓN SIMPLE PARA OBTENER UID
   ========================================================= */

uint8_t RFID_ReadUID(uint8_t *uid)
{
    uint8_t atqa[2];


    /* Primero comprobar que existe tarjeta */
    if (
        RFID_Request(atqa)
        != RFID_OK
    )
    {
        return RFID_NOTAG;
    }


    /* Obtener UID */
    if (
        RFID_Anticollision(uid)
        != RFID_OK
    )
    {
        return RFID_ERROR;
    }


    return RFID_OK;
}


/* =========================================================
   OBTENER VERSIÓN
   ========================================================= */

uint8_t RFID_GetVersion(void)
{
    return RFID_ReadRegister(
        RFID_VERSION_REG
    );
}


/* =========================================================
   INICIALIZACIÓN
   ========================================================= */

void RFID_Init(void)
{
    RFID_Unselect();


    /* Reset físico */
    HAL_GPIO_WritePin(
        RFID_RST_GPIO_Port,
        RFID_RST_Pin,
        GPIO_PIN_RESET
    );

    HAL_Delay(5);

    HAL_GPIO_WritePin(
        RFID_RST_GPIO_Port,
        RFID_RST_Pin,
        GPIO_PIN_SET
    );

    HAL_Delay(50);


    /* Reset interno */
    RFID_WriteRegister(
        RFID_COMMAND_REG,
        RFID_CMD_SOFT_RESET
    );

    HAL_Delay(50);


    /*
     * Configuración del temporizador
     */
    RFID_WriteRegister(
        RFID_TMODE_REG,
        0x8D
    );

    RFID_WriteRegister(
        RFID_TPRESCALER_REG,
        0x3E
    );

    RFID_WriteRegister(
        RFID_TRELOAD_L_REG,
        30
    );

    RFID_WriteRegister(
        RFID_TRELOAD_H_REG,
        0
    );


    /*
     * Configuración de modulación
     */
    RFID_WriteRegister(
        RFID_TX_ASK_REG,
        0x40
    );

    RFID_WriteRegister(
        RFID_MODE_REG,
        0x3D
    );


    /* Encender antena */
    RFID_SetBitMask(
        RFID_TX_CONTROL_REG,
        0x03
    );
}
