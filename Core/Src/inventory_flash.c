#include "inventory_flash.h"
#include "stm32f3xx_hal_flash_ex.h"


/*
 * STM32F302R8:
 * Flash total: 64 KB
 * Página: 2 KB
 *
 * Última página reservada:
 * 0x0800F800 - 0x0800FFFF
 */

#define INVENTORY_FLASH_ADDRESS   0x0800F800U

/*
 * Firma para saber si existen datos válidos.
 */
#define INVENTORY_FLASH_MAGIC     0x494E5631U


/* =========================================================
   GUARDAR ESTADOS
   ========================================================= */

HAL_StatusTypeDef InventoryFlash_Save(uint8_t stateMask)
{
    FLASH_EraseInitTypeDef eraseInit = {0};

    uint32_t pageError = 0;

    HAL_StatusTypeDef status;


    /* Desbloquear memoria Flash */
    HAL_FLASH_Unlock();


    /* Borrar página reservada */
    eraseInit.TypeErase   = FLASH_TYPEERASE_PAGES;
    eraseInit.PageAddress = INVENTORY_FLASH_ADDRESS;
    eraseInit.NbPages     = 1;


    status = HAL_FLASHEx_Erase(
        &eraseInit,
        &pageError
    );


    if (status != HAL_OK)
    {
        HAL_FLASH_Lock();

        return HAL_ERROR;
    }


    /* Guardar firma */
    status = HAL_FLASH_Program(
        FLASH_TYPEPROGRAM_WORD,
        INVENTORY_FLASH_ADDRESS,
        INVENTORY_FLASH_MAGIC
    );


    if (status != HAL_OK)
    {
        HAL_FLASH_Lock();

        return HAL_ERROR;
    }


    /* Guardar estados de los 4 artículos */
    status = HAL_FLASH_Program(
        FLASH_TYPEPROGRAM_WORD,
        INVENTORY_FLASH_ADDRESS + 4,
        (uint32_t)stateMask
    );


    /* Bloquear nuevamente la Flash */
    HAL_FLASH_Lock();


    return status;
}


/* =========================================================
   CARGAR ESTADOS
   ========================================================= */

uint8_t InventoryFlash_Load(uint8_t *stateMask)
{
    uint32_t magic;
    uint32_t storedState;


    magic =
        *(volatile uint32_t *)
        INVENTORY_FLASH_ADDRESS;


    storedState =
        *(volatile uint32_t *)
        (INVENTORY_FLASH_ADDRESS + 4);


    /*
     * Verificar que haya datos válidos.
     */
    if (magic != INVENTORY_FLASH_MAGIC)
    {
        return 0;
    }


    /*
     * Solo deben utilizarse los primeros 4 bits.
     */
    if (storedState & 0xFFFFFFF0U)
    {
        return 0;
    }


    *stateMask = (uint8_t)storedState;


    return 1;
}
