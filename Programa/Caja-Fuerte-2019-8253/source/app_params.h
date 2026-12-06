#ifndef APP_PARAMS_H
#define APP_PARAMS_H

/* Parametros de la caja fuerte (todos en un solo lugar) */
#define APP_PIN_LEN             4U
#define APP_PIN_DEFAULT         "1234"
#define APP_MAX_ATTEMPTS        3U
#define APP_ALARM_MS            15000U     /* bloqueo tras 3 PIN incorrectos */
#define APP_AUTOCLOSE_MS        10000U     /* cierre automatico sin actividad */

#define APP_LCD_PERIOD_MS       100U       /* cada cuanto se revisa si cambio el texto */
#define APP_MATRIX_PERIOD_MS    50U
#define APP_ALARM_BLINK_MS      250U       /* parpadeo del LED rojo y de la X */

/* Matriz MAX7219: si el icono sale girado o en espejo, cambia estos dos */
#define APP_MATRIX_FLIP_BITS    0U         /* 1: invierte el orden de las columnas */
#define APP_MATRIX_FLIP_ROWS    0U         /* 1: invierte el orden de las filas */
#define APP_MATRIX_INTENSITY    3U         /* 0 a 15 */

/* LEDs: 1 = se encienden con nivel alto (LED con resistencia hacia GND) */
#define APP_LED_ACTIVE_HIGH     1U

#endif
