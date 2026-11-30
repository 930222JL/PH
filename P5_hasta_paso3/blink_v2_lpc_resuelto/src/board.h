/* *****************************************************************************
 * P.H.2024: define la placa de desarrollo con la que estamos trabajando (pines, numero deleds, etc
 * forma parte del HAL
 *
 * P5: configuracion de la tira de LEDs WS2812B (macros LEDSTRIP_*). Cada placa
 * define sus valores por defecto con #ifndef, asi un target de Keil puede
 * sobreescribirlos con -D (p.e. -DLEDSTRIP_NUM_LEDS=162 -DLEDSTRIP_TX=1).
 */

#ifndef BOARD
#define BOARD

/* Metodos de transmision a la tira (valor de LEDSTRIP_TX) */
#define LEDSTRIP_TX_GPIO     1   /* bit-banging con GPIO: la CPU esta ocupada durante el envio */
#define LEDSTRIP_TX_SPI_DMA  2   /* SPIM + EasyDMA: asincrono, termina por IRQ (solo nRF52840) */
#define LEDSTRIP_TX_MOCK     3   /* HAL simulado, solo para pruebas automaticas */

/* Maximo de LEDs que admite el software (tira mas larga de las maquetas) */
#define LEDSTRIP_MAX_LEDS    162

#if defined (LPC2105_simulador)
	#include "board_lpc.h"
#elif defined(BOARD_PCA10056)
	#include "board_nrf52840dk.h"
#elif defined(BOARD_PCA10059)
  #include "board_nrf52840_dongle.h"	
#else
	#error "Board is not defined"
#endif

/* Comprobaciones de la configuracion de la tira */
#if (LEDSTRIP_NUM_LEDS < 1) || (LEDSTRIP_NUM_LEDS > LEDSTRIP_MAX_LEDS)
	#error "LEDSTRIP_NUM_LEDS debe estar entre 1 y LEDSTRIP_MAX_LEDS"
#endif
#if (LEDSTRIP_TX != LEDSTRIP_TX_GPIO) && (LEDSTRIP_TX != LEDSTRIP_TX_SPI_DMA) && (LEDSTRIP_TX != LEDSTRIP_TX_MOCK)
	#error "LEDSTRIP_TX no valido"
#endif
#endif
