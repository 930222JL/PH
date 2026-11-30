/* *****************************************************************************
 * hal_ws2812.h: interfaz HAL comun para transmitir un fotograma a una tira de
 * LEDs WS2812B (24 bits por LED, orden GRB, MSB primero, 800 kbit/s).
 *
 * El HAL conoce el protocolo de la tira y el procesador; NO conoce la paleta, el
 * brillo ni el juego. Pin, numero de LEDs y tiempo de reset salen de board.h.
 *
 * Implementaciones (se elige con LEDSTRIP_TX en board.h, solo una se compila):
 *   - hal_ws2812_gpio_nrf.c : bit-banging con GPIO y contador de ciclos DWT (nRF52840)
 *   - hal_ws2812_spi_nrf.c  : SPIM + EasyDMA, asincrono (nRF52840)
 *   - hal_ws2812_gpio_lpc.c : bit-banging con GPIO y Timer1 (LPC2105)
 *   - hal_ws2812_mock.c     : simulado, para pruebas automaticas
 *
 * CONTRATO (igual para todas las implementaciones):
 *   1. hal_ws2812_enviar consume o COPIA el buffer antes de volver; despues el
 *      llamador puede reutilizarlo (el HAL nunca conserva el puntero).
 *   2. Si hay una transmision en curso devuelve false y no toca nada.
 *   3. Por cada envio aceptado se invoca EXACTAMENTE una vez el callback de fin:
 *        - implementaciones asincronas (SPI): desde la IRQ de fin de DMA;
 *        - implementaciones sincronas (GPIO): desde dentro de hal_ws2812_enviar.
 *      Por eso el callback debe ser corto, no bloquear y ser seguro desde IRQ.
 * ****************************************************************************/
#ifndef HAL_WS2812_H
#define HAL_WS2812_H

#include <stdint.h>
#include <stdbool.h>

/* Callback de fin de transmision (ver contrato, punto 3) */
typedef void (*hal_ws2812_cb_fin_t)(void);

/* Configura pines y perifericos. cb_fin se invocara al acabar cada envio.
 * Devuelve false si no se pudo iniciar. */
bool hal_ws2812_iniciar(hal_ws2812_cb_fin_t cb_fin);

/* Transmite n_leds LEDs. rgb apunta a 3*n_leds bytes: R,G,B de cada LED en
 * orden (el HAL reordena a GRB). n_leds se limita a LEDSTRIP_NUM_LEDS.
 * Devuelve true si la transmision se ha aceptado. */
bool hal_ws2812_enviar(const uint8_t *rgb, uint32_t n_leds);

/* true si hay una transmision en curso */
bool hal_ws2812_ocupado(void);

#endif /* HAL_WS2812_H */
