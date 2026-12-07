/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "rfid.h"
#include "inventory.h"
#include "inventory_flash.h"
#include "rtc.h"
#include "lcd.h"
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

SPI_HandleTypeDef hspi3;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
uint8_t rfid_uid[4];
uint8_t rfid_status;

uint8_t cardHandled = 0;

char uart_buffer[150];

RTC_DateTime rtc_time;
uint8_t saved_state_mask;


/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI3_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_I2C1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI3_Init();
  MX_USART2_UART_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */

  {
      sprintf(uart_buffer,
              "[RTC] Fecha y hora configuradas correctamente\r\n");

      HAL_UART_Transmit(
          &huart2,
          (uint8_t *)uart_buffer,
          strlen(uart_buffer),
          HAL_MAX_DELAY
      );
  }
  /*
     ESPERA DE ESTABILIZACION
     ========================================================= */

  HAL_Delay(500);


  /*
     LCD 16x2
     ========================================================= */

  LCD_Init();
  LCD_Clear();

  LCD_SetCursor(0, 0);
  LCD_SendString("INVENTARIO RFID");

  LCD_SetCursor(1, 0);
  LCD_SendString("ACERQUE TARJETA");


  /*
     INVENTARIO
     ========================================================= */

  Inventory_Init();
  /*
     RESTAURAR INVENTARIO DESDE FLASH
     ========================================================= */

  if (InventoryFlash_Load(&saved_state_mask))
  {
      Inventory_ApplyStateMask(saved_state_mask);

      sprintf(
          uart_buffer,
          "[FLASH] Inventario restaurado\r\n"
          "[FLASH] Disponibles: %d de %d\r\n",
          Inventory_GetAvailableCount(),
          INVENTORY_TOTAL_ITEMS
      );

      HAL_UART_Transmit(
          &huart2,
          (uint8_t *)uart_buffer,
          strlen(uart_buffer),
          HAL_MAX_DELAY
      );
  }
  else
  {
      /*
       * Primera ejecución:
       * todos comienzan disponibles.
       */
      saved_state_mask = Inventory_GetStateMask();

      if (InventoryFlash_Save(saved_state_mask) == HAL_OK)
      {
          sprintf(
              uart_buffer,
              "[FLASH] Estado inicial creado\r\n"
          );
      }
      else
      {
          sprintf(
              uart_buffer,
              "[ERROR] No se pudo iniciar Flash\r\n"
          );
      }

      HAL_UART_Transmit(
          &huart2,
          (uint8_t *)uart_buffer,
          strlen(uart_buffer),
          HAL_MAX_DELAY
      );
  }

  /* =========================================================
     RTC DS3231
     ========================================================= */

  RTC_Init();

  if (RTC_IsConnected())
  {
      sprintf(
          uart_buffer,
          "[RTC] DS3231 detectado correctamente\r\n"
      );

      HAL_UART_Transmit(
          &huart2,
          (uint8_t *)uart_buffer,
          strlen(uart_buffer),
          HAL_MAX_DELAY
      );
  }
  else
  {
      sprintf(
          uart_buffer,
          "[ERROR] DS3231 no detectado\r\n"
      );

      HAL_UART_Transmit(
          &huart2,
          (uint8_t *)uart_buffer,
          strlen(uart_buffer),
          HAL_MAX_DELAY
      );
  }

  /*
     RFID RC522
     = */

  RFID_Init();


  /*
     MENSAJE INICIAL UART
    */

  sprintf(
      uart_buffer,

      "\r\n"
      "================================\r\n"
      " SISTEMA DE INVENTARIO RFID\r\n"
      "================================\r\n"
      "Sistema iniciado correctamente.\r\n"
  );

  HAL_UART_Transmit(
      &huart2,
      (uint8_t *)uart_buffer,
      strlen(uart_buffer),
      HAL_MAX_DELAY
  );


  /*
     COMPROBAR VERSION RC522
*/

  uint8_t version = RFID_GetVersion();

  sprintf(
      uart_buffer,
      "Version RC522: 0x%02X\r\n"
      "Esperando tarjeta...\r\n\r\n",
      version
  );

  HAL_UART_Transmit(
      &huart2,
      (uint8_t *)uart_buffer,
      strlen(uart_buffer),
      HAL_MAX_DELAY
  );


  /* Dejar nuevamente la pantalla principal */
  LCD_Clear();

  LCD_SetCursor(0, 0);
  LCD_SendString("INVENTARIO RFID");

  LCD_SetCursor(1, 0);
  LCD_SendString("ACERQUE TARJETA");

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    /* Leer RFID */
    rfid_status = RFID_ReadUID(rfid_uid);


    /* =====================================================
       TARJETA DETECTADA
       ===================================================== */

    if (rfid_status == RFID_OK)
    {
        /*
         * Procesar solamente una vez.
         * La tarjeta debe retirarse antes de volver
         * a registrarse.
         */
        if (cardHandled == 0)
        {
            cardHandled = 1;


            /* Mostrar UID por UART */
            sprintf(
                uart_buffer,
                "\r\nTarjeta detectada\r\n"
                "UID: %02X %02X %02X %02X\r\n",
                rfid_uid[0],
                rfid_uid[1],
                rfid_uid[2],
                rfid_uid[3]
            );

            HAL_UART_Transmit(
                &huart2,
                (uint8_t *)uart_buffer,
                strlen(uart_buffer),
                HAL_MAX_DELAY
            );


            /* Buscar UID en el inventario */
            int8_t itemIndex = Inventory_FindByUID(rfid_uid);


            /* =================================================
               ARTICULO REGISTRADO
               ================================================= */

            if (itemIndex >= 0)
            {
                /* Leer fecha y hora actual */
                RTC_GetDateTime(&rtc_time);


                /* Guardar estado anterior */
                ItemStatus previousStatus =
                    Inventory_GetStatus(itemIndex);


                /* Cambiar estado */
                Inventory_ToggleStatus(itemIndex);


                /* =============================================
                   SALIDA
                   ============================================= */

                if (previousStatus == ITEM_AVAILABLE)
                {
                    sprintf(
                        uart_buffer,

                        "\r\n"
                        "%02d/%02d/20%02d  "
                        "%02d:%02d:%02d\r\n"
                        "ARTICULO: %s\r\n"
                        "MOVIMIENTO: SALIDA\r\n"
                        "ESTADO: PRESTADO\r\n",

                        rtc_time.date,
                        rtc_time.month,
                        rtc_time.year,

                        rtc_time.hours,
                        rtc_time.minutes,
                        rtc_time.seconds,

                        Inventory_GetName(itemIndex)
                    );


                    /* LCD */
                    LCD_Clear();

                    LCD_SetCursor(0, 0);
                    LCD_SendString(
                        Inventory_GetName(itemIndex)
                    );

                    LCD_SetCursor(1, 0);
                    LCD_SendString("SALIDA");
                }


                /*
                   ENTRADA
                   ============================================= */

                else
                {
                    sprintf(
                        uart_buffer,

                        "\r\n"
                        "%02d/%02d/20%02d  "
                        "%02d:%02d:%02d\r\n"
                        "ARTICULO: %s\r\n"
                        "MOVIMIENTO: ENTRADA\r\n"
                        "ESTADO: DISPONIBLE\r\n",

                        rtc_time.date,
                        rtc_time.month,
                        rtc_time.year,

                        rtc_time.hours,
                        rtc_time.minutes,
                        rtc_time.seconds,

                        Inventory_GetName(itemIndex)
                    );


                    /* LCD */
                    LCD_Clear();

                    LCD_SetCursor(0, 0);
                    LCD_SendString(
                        Inventory_GetName(itemIndex)
                    );

                    LCD_SetCursor(1, 0);
                    LCD_SendString("ENTRADA");
                }


                /* Enviar movimiento por UART */
                HAL_UART_Transmit(
                    &huart2,
                    (uint8_t *)uart_buffer,
                    strlen(uart_buffer),
                    HAL_MAX_DELAY
                );


                /*
                   LED VERDE
                   ============================================= */

                HAL_GPIO_WritePin(
                    LED_GREEN_GPIO_Port,
                    LED_GREEN_Pin,
                    GPIO_PIN_SET
                );


                /*
                   BUZZER DE CONFIRMACION
                   ============================================= */

                HAL_GPIO_WritePin(
                    BUZZER_GPIO_Port,
                    BUZZER_Pin,
                    GPIO_PIN_SET
                );

                HAL_Delay(100);

                HAL_GPIO_WritePin(
                    BUZZER_GPIO_Port,
                    BUZZER_Pin,
                    GPIO_PIN_RESET
                );


                HAL_Delay(700);


                /* Apagar LED verde */
                HAL_GPIO_WritePin(
                    LED_GREEN_GPIO_Port,
                    LED_GREEN_Pin,
                    GPIO_PIN_RESET
                );


                /*
                   MOSTRAR DISPONIBILIDAD POR UART
                   ============================================= */

                sprintf(
                    uart_buffer,
                    "Disponibles: %d de %d\r\n"
                    "-------------------------------\r\n",

                    Inventory_GetAvailableCount(),
                    INVENTORY_TOTAL_ITEMS
                );


                HAL_UART_Transmit(
                    &huart2,
                    (uint8_t *)uart_buffer,
                    strlen(uart_buffer),
                    HAL_MAX_DELAY
                );
            }


            /* =================================================
               TARJETA NO REGISTRADA
               ================================================= */

            else
            {
                sprintf(
                    uart_buffer,

                    "\r\n"
                    "TARJETA NO REGISTRADA\r\n"
                    "ACCESO DENEGADO\r\n"
                    "-------------------------------\r\n"
                );


                HAL_UART_Transmit(
                    &huart2,
                    (uint8_t *)uart_buffer,
                    strlen(uart_buffer),
                    HAL_MAX_DELAY
                );


                /* LCD */
                LCD_Clear();

                LCD_SetCursor(0, 0);
                LCD_SendString("TARJETA");

                LCD_SetCursor(1, 0);
                LCD_SendString("NO REGISTRADA");


                /* Encender LED rojo */
                HAL_GPIO_WritePin(
                    LED_RED_GPIO_Port,
                    LED_RED_Pin,
                    GPIO_PIN_SET
                );


                /* =============================================
                   DOS PITIDOS DE ERROR
                   ============================================= */

                for (uint8_t i = 0; i < 2; i++)
                {
                    HAL_GPIO_WritePin(
                        BUZZER_GPIO_Port,
                        BUZZER_Pin,
                        GPIO_PIN_SET
                    );

                    HAL_Delay(150);


                    HAL_GPIO_WritePin(
                        BUZZER_GPIO_Port,
                        BUZZER_Pin,
                        GPIO_PIN_RESET
                    );

                    HAL_Delay(100);
                }


                HAL_Delay(500);


                /* Apagar LED rojo */
                HAL_GPIO_WritePin(
                    LED_RED_GPIO_Port,
                    LED_RED_Pin,
                    GPIO_PIN_RESET
                );
            }
        }
    }


    /* =====================================================
       TARJETA RETIRADA
       ===================================================== */

    else if (rfid_status == RFID_NOTAG)
    {
        /*
         * Permitir que una tarjeta vuelva
         * a ser procesada después de retirarla.
         */
        if (cardHandled == 1)
        {
            cardHandled = 0;


            /* Volver a pantalla principal */
            LCD_Clear();

            LCD_SetCursor(0, 0);
            LCD_SendString("INVENTARIO RFID");

            LCD_SetCursor(1, 0);
            LCD_SendString("ACERQUE TARJETA");
        }
    }



    HAL_Delay(50);

  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL16;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_I2C1;
  PeriphClkInit.I2c1ClockSelection = RCC_I2C1CLKSOURCE_HSI;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x00201D2B;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief SPI3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI3_Init(void)
{

  /* USER CODE BEGIN SPI3_Init 0 */

  /* USER CODE END SPI3_Init 0 */

  /* USER CODE BEGIN SPI3_Init 1 */

  /* USER CODE END SPI3_Init 1 */
  /* SPI3 parameter configuration*/
  hspi3.Instance = SPI3;
  hspi3.Init.Mode = SPI_MODE_MASTER;
  hspi3.Init.Direction = SPI_DIRECTION_2LINES;
  hspi3.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi3.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi3.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi3.Init.NSS = SPI_NSS_SOFT;
  hspi3.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
  hspi3.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi3.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi3.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi3.Init.CRCPolynomial = 7;
  hspi3.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
  hspi3.Init.NSSPMode = SPI_NSS_PULSE_DISABLE;
  if (HAL_SPI_Init(&hspi3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI3_Init 2 */

  /* USER CODE END SPI3_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, LED_GREEN_Pin|LED_RED_Pin|LCD_D7_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, RFID_RST_Pin|RFID_CS_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, LD2_Pin|LCD_EN_Pin|LCD_D4_Pin|BUZZER_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, LCD_D5_Pin|LCD_D6_Pin|LCD_RS_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : LED_GREEN_Pin LED_RED_Pin LCD_D7_Pin */
  GPIO_InitStruct.Pin = LED_GREEN_Pin|LED_RED_Pin|LCD_D7_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : RFID_RST_Pin LD2_Pin LCD_EN_Pin LCD_D4_Pin
                           BUZZER_Pin RFID_CS_Pin */
  GPIO_InitStruct.Pin = RFID_RST_Pin|LD2_Pin|LCD_EN_Pin|LCD_D4_Pin
                          |BUZZER_Pin|RFID_CS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : LCD_D5_Pin LCD_D6_Pin LCD_RS_Pin */
  GPIO_InitStruct.Pin = LCD_D5_Pin|LCD_D6_Pin|LCD_RS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
