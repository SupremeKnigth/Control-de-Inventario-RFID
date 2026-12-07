# Sistema Inteligente de Inventario y Control de Activos mediante RFID

El proyecto consiste en desarrollar un sistema basado en STM32 para el registro y control de activos mediante tecnología RFID. Cada objeto del inventario estará asociado a una tarjeta RFID con un identificador único. Al acercar la tarjeta al lector, el sistema reconocerá automáticamente el elemento, mostrará su información y su estado (entrada o salida) en una pantalla LCD, activará una confirmación visual y sonora, y enviará el registro al computador mediante comunicación UART para su monitoreo. El sistema permitirá llevar un control básico del inventario de forma rápida, segura y sin contacto físico, integrando periféricos como SPI, UART, GPIO, temporizadores e interrupciones del STM32.

## Hardware principal

- STM32 NUCLEO-F302R8
- Lector RFID RC522
- Cuatro tarjetas RFID
- Pantalla LCD 16x2
- RTC DS3231
- LEDs de estado
- Buzzer

## Funciones implementadas

- Identificación de cuatro activos mediante UID RFID.
- Registro alternado de entrada y salida.
- Visualización del activo y movimiento en LCD.
- Fecha y hora mediante DS3231.
- Monitoreo de eventos mediante UART.
- Confirmación visual y sonora.
- Conteo de activos disponibles.
- Soporte para persistencia del estado del inventario mediante Flash interna.

## Activos registrados

- Multímetro
- Taladro
- Pinza amperimétrica
- Osciloscopio

## Estructura

- `Core/Inc` y `Core/Src`: aplicación y módulos del sistema.
- `Drivers/`: HAL y CMSIS para STM32F3.
- `Inventario RFID.ioc`: configuración de STM32CubeMX.
- `INVENTARIO RFID.pdf`: documentación del proyecto.
- `EVIDENCIA DE INVENTARIO RFID.mp4`: evidencia de funcionamiento.
