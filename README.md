# Caja fuerte electrónica con teclado, LCD, matriz de LEDs y buzzer

Proyecto final. Caja fuerte controlada por la FRDM-MCXA156 (MCXA156VLL, Cortex-M33). El usuario ingresa un PIN de 4 dígitos en un teclado 4x4. El estado se muestra en una LCD 16x2 (I2C), una matriz de LEDs 8x8 (MAX7219), dos LEDs y un buzzer pasivo. Tras 3 intentos fallidos el sistema se bloquea 15 s con alarma. Firmware modular en C, sin retardos bloqueantes.

## Integrantes

| Nombre | Matrícula | Usuario de GitHub |
|---|---|---|
| Mario Miguel | 2019-8253 | matamariomiguel |

## Hardware

FRDM-MCXA156, teclado 4x4, LCD 16x2 con PCF8574 (I2C 0x27), matriz 8x8 con MAX7219, buzzer pasivo, LED verde y rojo con resistencias de 330 Ω, pulsador SW2 de la tarjeta.

## Herramientas

MCUXpresso IDE v25.6.136, SDK 25.06.00, compilación con `-Wall -Wextra`.

## Estructura del repositorio

- `firmware/`: proyecto de MCUXpresso (código fuente en `firmware/source/`).
- `docs/`: documentos del proyecto.
- `docs/evidencias/`: fotos, capturas y registros de la UART.
- `datos/`: datos de las pruebas.

## Funcionamiento

| Estado | LED | Matriz 8x8 | LCD |
|---|---|---|---|
| Bloqueada | Rojo fijo | Candado con barra de progreso | `BLOQUEADA I:n/3` y `PIN: **__` |
| Abierta | Verde fijo | Palomita | `CAJA ABIERTA` y cuenta regresiva |
| Cambio de PIN | Verde fijo | Letra P con barra de progreso | `NUEVO PIN #=OK` |
| Alarma | Rojo parpadeante | X parpadeante | `ALARMA BLOQUEO` y segundos restantes |

Teclas: `0-9` dígito, `#` confirma, `*` borra, `A` cambia el PIN (caja abierta), `B` cierra o cancela, SW2 cierra al instante.
PIN inicial: 1234. La caja abierta se cierra sola a los 10 s sin actividad.

## Compilación y ejecución

1. Importar `firmware/` en MCUXpresso IDE.
2. Compilar en Debug y cargar con la sonda MCU-Link.
3. Abrir la terminal serial a 115200 8N1.

## Estado del proyecto

En desarrollo por etapas. Este README se actualiza al terminar cada una.
