/* hal_ws2812_mock.h: ayudas de prueba del HAL simulado (LEDSTRIP_TX_MOCK) */
#ifndef HAL_WS2812_MOCK_H
#define HAL_WS2812_MOCK_H
#include <stdint.h>

/* Da por terminada la transmision en curso: libera el HAL e invoca el callback de fin,
 * como haria la IRQ de fin de DMA. Si no hay transmision en curso no hace nada. */
void hal_ws2812_mock_completar(void);

/* Ultimo fotograma recibido (3*n bytes RGB) y su numero de LEDs */
const uint8_t *hal_ws2812_mock_ultimo(uint32_t *n_leds);

/* Numero de envios aceptados desde hal_ws2812_iniciar */
uint32_t hal_ws2812_mock_envios(void);

/* Numero de envios rechazados por estar ocupado */
uint32_t hal_ws2812_mock_rechazos(void);

#endif
