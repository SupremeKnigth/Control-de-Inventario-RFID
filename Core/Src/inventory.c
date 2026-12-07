#include "inventory.h"

#include <string.h>


/*
 * INVENTARIO DEL SISTEMA
 *
 * Los UID actuales son provisionales.
 * Cuando leamos nuestras tarjetas reales con el RC522,
 * sustituiremos estos valores.
 */


		static InventoryItem items[INVENTORY_TOTAL_ITEMS] =
		{
		    {
		        {0x54, 0x8B, 0x0B, 0x07},
		        "MULTIMETRO",
		        ITEM_AVAILABLE
		    },

		    {
		        {0xE6, 0x91, 0x70, 0x36},
		        "TALADRO",
		        ITEM_AVAILABLE
		    },

		    {
		        {0x0B, 0xC8, 0x25, 0x07},
		        "PINZA AMPERIMETRICA",
		        ITEM_AVAILABLE
		    },

		    {
		        {0x91, 0xB7, 0x5D, 0x9E},
		        "OSCILOSCOPIO",
		        ITEM_AVAILABLE
		    }
		};


/* =========================================================
   INICIALIZACIÓN
   ========================================================= */

void Inventory_Init(void)
{
    uint8_t i;

    for (i = 0; i < INVENTORY_TOTAL_ITEMS; i++)
    {
        items[i].status = ITEM_AVAILABLE;
    }
}


/* =========================================================
   BUSCAR UID
   ========================================================= */

int8_t Inventory_FindByUID(uint8_t *uid)
{
    uint8_t i;

    for (i = 0; i < INVENTORY_TOTAL_ITEMS; i++)
    {
        if (memcmp(items[i].uid, uid, 4) == 0)
        {
            return i;
        }
    }

    /* UID no registrado */
    return -1;
}


/* =========================================================
   CAMBIAR ESTADO
   ========================================================= */

void Inventory_ToggleStatus(uint8_t index)
{
    if (index >= INVENTORY_TOTAL_ITEMS)
    {
        return;
    }


    if (items[index].status == ITEM_AVAILABLE)
    {
        items[index].status = ITEM_LOANED;
    }
    else
    {
        items[index].status = ITEM_AVAILABLE;
    }
}


/* =========================================================
   OBTENER NOMBRE
   ========================================================= */

const char *Inventory_GetName(uint8_t index)
{
    if (index >= INVENTORY_TOTAL_ITEMS)
    {
        return "DESCONOCIDO";
    }

    return items[index].name;
}


/* =========================================================
   OBTENER ESTADO
   ========================================================= */

ItemStatus Inventory_GetStatus(uint8_t index)
{
    if (index >= INVENTORY_TOTAL_ITEMS)
    {
        return ITEM_AVAILABLE;
    }

    return items[index].status;
}


/* =========================================================
   ESTADO EN TEXTO
   ========================================================= */

const char *Inventory_GetStatusText(uint8_t index)
{
    if (index >= INVENTORY_TOTAL_ITEMS)
    {
        return "ERROR";
    }


    if (items[index].status == ITEM_AVAILABLE)
    {
        return "DISPONIBLE";
    }
    else
    {
        return "PRESTADO";
    }
}


/* =========================================================
   CONTAR DISPONIBLES
   ========================================================= */

uint8_t Inventory_GetAvailableCount(void)
{
    uint8_t i;

    uint8_t available = 0;


    for (i = 0; i < INVENTORY_TOTAL_ITEMS; i++)
    {
        if (items[i].status == ITEM_AVAILABLE)
        {
            available++;
        }
    }


    return available;
}

/* =========================================================
   OBTENER ESTADOS DE LOS ARTICULOS
   0 = DISPONIBLE
   1 = PRESTADO
   ========================================================= */

uint8_t Inventory_GetStateMask(void)
{
    uint8_t mask = 0;

    for (uint8_t i = 0; i < INVENTORY_TOTAL_ITEMS; i++)
    {
        if (items[i].status == ITEM_LOANED)
        {
            mask |= (1U << i);
        }
    }

    return mask;
}


/* =========================================================
   RESTAURAR ESTADOS
   ========================================================= */

void Inventory_ApplyStateMask(uint8_t mask)
{
    for (uint8_t i = 0; i < INVENTORY_TOTAL_ITEMS; i++)
    {
        if (mask & (1U << i))
        {
            items[i].status = ITEM_LOANED;
        }
        else
        {
            items[i].status = ITEM_AVAILABLE;
        }
    }
}
