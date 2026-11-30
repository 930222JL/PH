/* *****************************************************************************
 * hal_ws2812_gpio_lpc.c: tira WS2812B por bit-banging con GPIO (LPC2105).
 *
 * El LPC2105 no tiene SPI+DMA: solo GPIO. Esta implementacion es para el
 * SIMULADOR de Keil: las esperas son bucles de cuenta (valores del ejemplo del
 * profesor, WS2812_PH_2026) SIN calibrar, utiles para ver el protocolo en el
 * analizador logico, no para manejar LEDs reales. (No se usa el Timer1 de
 * hal_tiempo: ese contador se reinicia en cada MR0 y puede no estar arrancado.)
 * Las IRQ solo se bloquean durante los 24 bits de un LED.
 * Transmision SINCRONA: el callback de fin se invoca desde dentro de enviar().
 * ****************************************************************************/
#include <LPC210x.H>
#include "board.h"

#if LEDSTRIP_TX == LEDSTRIP_TX_GPIO

#include "hal_ws2812.h"
#include "hal_irq.h"

#define CUENTA_T0H    12u
#define CUENTA_T0L    44u
#define CUENTA_T1H    40u
#define CUENTA_T1L    16u
#define CUENTA_RESET  1000u

static hal_ws2812_cb_fin_t s_cb;
static uint32_t s_mascara;

static void demora(uint32_t n){
	volatile uint32_t i;
	for(i=0; i<n; ++i){ }
}

bool hal_ws2812_iniciar(hal_ws2812_cb_fin_t cb_fin){
	s_cb = cb_fin;
	s_mascara = 1UL << LEDSTRIP_PIN;
	PINSEL0 &= ~(3UL << (LEDSTRIP_PIN * 2u));   /* funcion GPIO (00) */
	IOCLR = s_mascara;                          /* nivel bajo antes de ser salida */
	IODIR |= s_mascara;
	return true;
}

bool hal_ws2812_ocupado(void){ return false; }

static void enviar_byte(uint32_t v){
	for(int32_t b=7; b>=0; b--){
		uint32_t uno = (v & (1UL << b)) != 0u;
		IOSET = s_mascara;
		demora(uno ? CUENTA_T1H : CUENTA_T0H);
		IOCLR = s_mascara;
		demora(uno ? CUENTA_T1L : CUENTA_T0L);
	}
}

bool hal_ws2812_enviar(const uint8_t *rgb, uint32_t n_leds){
	if(n_leds > LEDSTRIP_NUM_LEDS) n_leds = LEDSTRIP_NUM_LEDS;
	for(uint32_t i=0; i<n_leds; i++){
		uint32_t estado = hal_irq_estado();
		hal_irq_desactivar();
		enviar_byte(rgb[3u*i + 1u]);      /* G */
		enviar_byte(rgb[3u*i + 0u]);      /* R */
		enviar_byte(rgb[3u*i + 2u]);      /* B */
		hal_irq_activar(estado);
	}
	IOCLR = s_mascara;
	demora(CUENTA_RESET);                 /* reset/latch */
	if(s_cb) s_cb();
	return true;
}

#endif /* LEDSTRIP_TX_GPIO */
