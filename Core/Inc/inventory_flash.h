#ifndef INC_INVENTORY_FLASH_H_
#define INC_INVENTORY_FLASH_H_

#include "main.h"

uint8_t InventoryFlash_Load(uint8_t *stateMask);

HAL_StatusTypeDef InventoryFlash_Save(uint8_t stateMask);

#endif /* INC_INVENTORY_FLASH_H_ */
