/* *****************************************************************************
 * hal_ws2812_mock.c: HAL simulado de la tira (LEDSTRIP_TX_MOCK).
 * No toca hardware. Guarda el ultimo fotograma y NO termina solo: la prueba
 * llama a hal_ws2812_mock_completar() para emular la IRQ de fin de transmision.
 * ****************************************************************************/
#include "board.h"

#if LEDSTRIP_TX == LEDSTRIP_TX_MOCK

#include "hal_ws2812.h"
#include "hal_ws2812_mock.h"

static hal_ws2812_cb_fin_t s_cb;
static volatile bool s_ocupado;
static uint8_t  s_ultimo[3u * LEDSTRIP_NUM_LEDS];
static uint32_t s_n_ultimo, s_envios, s_rechazos;

bool hal_ws2812_iniciar(hal_ws2812_cb_fin_t cb_fin){
	s_cb = cb_fin;
	s_ocupado = false;
	s_n_ultimo = s_envios = s_rechazos = 0;
	return true;
}

bool hal_ws2812_enviar(const uint8_t *rgb, uint32_t n_leds){
	if(s_ocupado){ s_rechazos++; return false; }
	if(n_leds > LEDSTRIP_NUM_LEDS) n_leds = LEDSTRIP_NUM_LEDS;
	for(uint32_t i=0;i<3u*n_leds;i++) s_ultimo[i] = rgb[i];   /* copia: contrato punto 1 */
	s_n_ultimo = n_leds;
	s_envios++;
	s_ocupado = true;
	return true;
}

bool hal_ws2812_ocupado(void){ return s_ocupado; }

void hal_ws2812_mock_completar(void){
	if(!s_ocupado) return;
	s_ocupado = false;
	if(s_cb) s_cb();
}

const uint8_t *hal_ws2812_mock_ultimo(uint32_t *n_leds){
	if(n_leds) *n_leds = s_n_ultimo;
	return s_ultimo;
}
uint32_t hal_ws2812_mock_envios(void){ return s_envios; }
uint32_t hal_ws2812_mock_rechazos(void){ return s_rechazos; }

#else
typedef int mock_unidad_vacia_t;   /* evita una unidad de traduccion vacia */
#endif /* LEDSTRIP_TX_MOCK */
