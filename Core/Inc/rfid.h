#ifndef INC_RFID_H_
#define INC_RFID_H_

#include "main.h"

/* =========================
   REGISTROS MFRC522
   ========================= */

#define RFID_COMMAND_REG        0x01
#define RFID_COM_IRQ_REG        0x04
#define RFID_ERROR_REG          0x06
#define RFID_FIFO_DATA_REG      0x09
#define RFID_FIFO_LEVEL_REG     0x0A
#define RFID_CONTROL_REG        0x0C
#define RFID_BIT_FRAMING_REG    0x0D

#define RFID_MODE_REG           0x11
#define RFID_TX_CONTROL_REG     0x14
#define RFID_TX_ASK_REG         0x15

#define RFID_TMODE_REG          0x2A
#define RFID_TPRESCALER_REG     0x2B
#define RFID_TRELOAD_H_REG      0x2C
#define RFID_TRELOAD_L_REG      0x2D

#define RFID_VERSION_REG        0x37


/* =========================
   COMANDOS MFRC522
   ========================= */

#define RFID_CMD_IDLE           0x00
#define RFID_CMD_TRANSCEIVE     0x0C
#define RFID_CMD_SOFT_RESET     0x0F


/* =========================
   COMANDOS DE TARJETA
   ========================= */

/* REQA */
#define RFID_PICC_REQA          0x26

/* Anticollision Cascade Level 1 */
#define RFID_PICC_ANTICOLL      0x93


/* =========================
   ESTADOS
   ========================= */

#define RFID_OK                 0
#define RFID_NOTAG              1
#define RFID_ERROR              2


/* =========================
   FUNCIONES
   ========================= */

void RFID_Init(void);

void RFID_WriteRegister(uint8_t reg, uint8_t value);
uint8_t RFID_ReadRegister(uint8_t reg);

void RFID_SetBitMask(uint8_t reg, uint8_t mask);
void RFID_ClearBitMask(uint8_t reg, uint8_t mask);

uint8_t RFID_GetVersion(void);

uint8_t RFID_Request(uint8_t *atqa);

uint8_t RFID_Anticollision(uint8_t *uid);

uint8_t RFID_ReadUID(uint8_t *uid);

#endif /* INC_RFID_H_ */
