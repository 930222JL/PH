/* *****************************************************************************
 * hal_ws2812_gpio_nrf.c: tira WS2812B por bit-banging con GPIO (nRF52840, 64 MHz).
 *
 * La CPU genera cada pulso. Para que la temporizacion NO dependa del nivel de
 * optimizacion ni del compilador se mide con el contador de ciclos del core
 * (DWT->CYCCNT) en vez de contar instrucciones. Ademas el codigo critico se
 * compila con -O3 (#pragma) aunque el resto del proyecto este en -O0.
 *
 *   bit 0: alto 24 ciclos (375 ns), bit completo 80 ciclos (1,25 us)
 *   bit 1: alto 48 ciclos (750 ns), bit completo 80 ciclos (1,25 us)
 *
 * Las IRQ solo se bloquean durante los 24 bits de UN led (~30 us); entre LEDs se
 * dejan pasar. Una IRQ entre LEDs solo alarga el nivel bajo, que es valido
 * mientras dure menos que el reset (50 us): las RSI del proyecto (encolar un
 * evento) duran unos pocos us. Latencia maxima de IRQ ~30 us en lugar de 4,9 ms.
 *
 * Transmision SINCRONA: el callback de fin se invoca desde dentro de enviar().
 * ****************************************************************************/
#include "board.h"

#if LEDSTRIP_TX == LEDSTRIP_TX_GPIO

#include <nrf.h>
#include "hal_ws2812.h"
#include "hal_irq.h"

#define CPU_MHZ        64u
#define T0H_CICLOS     24u
#define T1H_CICLOS     48u
#define TBIT_CICLOS    80u
#define RESET_CICLOS   (LEDSTRIP_RESET_US * CPU_MHZ)

#define PUERTO(pin) (((pin) >> 5) ? NRF_P1 : NRF_P0)

static hal_ws2812_cb_fin_t s_cb;
static NRF_GPIO_Type *s_puerto;
static uint32_t s_mascara;

bool hal_ws2812_iniciar(hal_ws2812_cb_fin_t cb_fin){
	s_cb = cb_fin;
	s_puerto  = PUERTO(LEDSTRIP_PIN);
	s_mascara = 1UL << (LEDSTRIP_PIN & 0x1Fu);

	s_puerto->OUTCLR = s_mascara;
	s_puerto->PIN_CNF[LEDSTRIP_PIN & 0x1Fu] =
		(GPIO_PIN_CNF_DIR_Output       << GPIO_PIN_CNF_DIR_Pos)   |
		(GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos) |
		(GPIO_PIN_CNF_PULL_Disabled    << GPIO_PIN_CNF_PULL_Pos)  |
		(GPIO_PIN_CNF_DRIVE_H0H1       << GPIO_PIN_CNF_DRIVE_Pos);   /* flancos rapidos */

	/* Habilita el contador de ciclos del core */
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	DWT->CYCCNT = 0;
	DWT->CTRL  |= DWT_CTRL_CYCCNTENA_Msk;
	return true;
}

bool hal_ws2812_ocupado(void){ return false; }   /* sincrona: nunca se queda ocupada */

/* --- codigo con temporizacion critica: siempre optimizado --- */
#pragma push
#pragma O3
#pragma Otime

/* Envia un byte (MSB primero). 't' es el instante de inicio del bit. */
static void enviar_byte(uint32_t v){
	NRF_GPIO_Type *p = s_puerto;
	const uint32_t m = s_mascara;
	for(int32_t b=7; b>=0; b--){
		uint32_t alto = (v & (1UL << b)) ? T1H_CICLOS : T0H_CICLOS;  /* se calcula antes de t */
		uint32_t t = DWT->CYCCNT;
		p->OUTSET = m;
		while((DWT->CYCCNT - t) < alto){ }
		p->OUTCLR = m;
		while((DWT->CYCCNT - t) < TBIT_CICLOS){ }
	}
}

static void esperar_ciclos(uint32_t ciclos){
	uint32_t t = DWT->CYCCNT;
	while((DWT->CYCCNT - t) < ciclos){ }
}

bool hal_ws2812_enviar(const uint8_t *rgb, uint32_t n_leds){
	if(n_leds > LEDSTRIP_NUM_LEDS) n_leds = LEDSTRIP_NUM_LEDS;
	for(uint32_t i=0; i<n_leds; i++){
		uint32_t estado = hal_irq_estado();       /* seccion critica por LED: se restaura el estado previo */
		hal_irq_desactivar();
		enviar_byte(rgb[3u*i + 1u]);              /* G */
		enviar_byte(rgb[3u*i + 0u]);              /* R */
		enviar_byte(rgb[3u*i + 2u]);              /* B */
		hal_irq_activar(estado);
	}
	esperar_ciclos(RESET_CICLOS);                 /* nivel bajo prolongado: latch */
	if(s_cb) s_cb();                              /* fin (sincrono) */
	return true;
}

#pragma pop

#else
typedef int gpio_nrf_unidad_vacia_t;   /* evita una unidad de traduccion vacia */
#endif /* LEDSTRIP_TX_GPIO */
