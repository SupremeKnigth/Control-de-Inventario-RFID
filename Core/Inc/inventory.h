#ifndef INC_INVENTORY_H_
#define INC_INVENTORY_H_

#include "main.h"

#define INVENTORY_TOTAL_ITEMS 4

typedef enum
{
    ITEM_AVAILABLE = 0,
    ITEM_LOANED
} ItemStatus;

typedef struct
{
    uint8_t uid[4];
    char name[21];
    ItemStatus status;

} InventoryItem;


/* Inicializar inventario */
void Inventory_Init(void);

/* Buscar artículo por UID */
int8_t Inventory_FindByUID(uint8_t *uid);

/* Cambiar entrada/salida */
void Inventory_ToggleStatus(uint8_t index);

/* Obtener nombre */
const char *Inventory_GetName(uint8_t index);

/* Obtener estado */
ItemStatus Inventory_GetStatus(uint8_t index);

/* Obtener estado como texto */
const char *Inventory_GetStatusText(uint8_t index);

/* Número de artículos disponibles */
uint8_t Inventory_GetAvailableCount(void);

uint8_t Inventory_GetStateMask(void);
void Inventory_ApplyStateMask(uint8_t mask);

#endif /* INC_INVENTORY_H_ */
