#if defined(RELEASE) || defined(DEBUG)
/* *****************************************************************************
 * hal_ws2812_spi.c: tira WS2812B con SPIM3 + EasyDMA (nRF52840)
 *
 * ARREGLO (no se pintaba la tira):
 *
 * 1) Errata 198 del nRF52840 ("SPIM3 transmit data might be corrupted"):
 *    si la CPU accede al mismo bloque de RAM que el SPIM3 mientras el EasyDMA
 *    esta leyendo el buffer de transmision, los datos que salen por MOSI se
 *    corrompen. Antes el buffer estaba en 0x200008d8, en el bloque RAM0
 *    (0x20000000-0x20001FFF), junto con la cola de eventos, las alarmas, las
 *    suscripciones y el heap (donde caian los arrays de tamano variable del
 *    driver). La CPU tocaba ese bloque continuamente durante cada envio, asi
 *    que la tira recibia basura.
 *    Solucion de Nordic: dejar un bloque de RAM SOLO para el buffer. RAM0..RAM7
 *    son bloques de 8 KB, asi que el buffer ocupa un bloque entero de 8 KB
 *    alineado a 8 KB: nada mas puede caer en ese bloque.
 *    (Comprobad en el .map que s_dma_buffer queda por debajo de 0x20010000;
 *    por encima de esa direccion la RAM es un unico bloque de 192 KB.)
 *
 * 2) Los pines del SPI se configuran como salida a 0 con fuerza alta (H0H1)
 *    antes de habilitar el SPIM, para que los flancos a 4 MHz sean limpios.
 * ****************************************************************************/
#include "hal_spi_easydma.h"
#include "hal_ws2812.h"
#include <nrf.h>
#include <string.h>

#define MAX_LEDS 162
#define BYTES_LED 15
#define BYTES_RESET 160
#define BYTES_DATOS (MAX_LEDS*BYTES_LED)
#define BYTES_FRAME (BYTES_DATOS+BYTES_RESET)

#define BLOQUE_RAM_BYTES 8192u		/* tamano de RAM0..RAM7 */
#define PIN_MAXIMO 31

#if BYTES_FRAME > BLOQUE_RAM_BYTES
	#error "La trama SPI no cabe en un bloque de RAM"
#endif

/* Buffer que lee el EasyDMA: un bloque de RAM entero y solo para el (errata 198) */
static uint8_t s_dma_buffer[BLOQUE_RAM_BYTES] __attribute__((aligned(8192)));
static volatile bool s_busy=false;
static bool s_initialized=false;

/* Pin como salida a 0, sin buffer de entrada y con fuerza alta (H0H1) */
static void configurar_pin_salida(uint8_t puerto, int8_t pin){
	NRF_GPIO_Type *gpio = (puerto != 0u) ? NRF_P1 : NRF_P0;
	gpio->OUTCLR = (1UL << (uint32_t)pin);
	gpio->PIN_CNF[(uint32_t)pin] =
		(GPIO_PIN_CNF_DIR_Output       << GPIO_PIN_CNF_DIR_Pos)   |
		(GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos) |
		(GPIO_PIN_CNF_PULL_Disabled    << GPIO_PIN_CNF_PULL_Pos)  |
		(GPIO_PIN_CNF_DRIVE_H0H1       << GPIO_PIN_CNF_DRIVE_Pos) |
		(GPIO_PIN_CNF_SENSE_Disabled   << GPIO_PIN_CNF_SENSE_Pos);
}

/* El reloj del SPIM sale del HFCLK. Por defecto el nRF52840 usa el oscilador
 * RC interno (HFINT), que tiene bastante error: los 250 ns del bit '0' de la
 * tira se quedan en el limite y la tira no entiende la trama. Se arranca el
 * cristal externo de 32 MHz (HFXO) y se espera a que sea estable. */
static void arrancar_cristal_hf(void){
	if((NRF_CLOCK->HFCLKSTAT & CLOCK_HFCLKSTAT_SRC_Msk) != 0u) return;	/* ya va con el cristal */
	NRF_CLOCK->EVENTS_HFCLKSTARTED = 0;
	NRF_CLOCK->TASKS_HFCLKSTART = 1;
	while(NRF_CLOCK->EVENTS_HFCLKSTARTED == 0){ }
}

/* Callback de hal_spi_easydma: se ejecuta en la RSI del SPIM3 */
static void fin_trama(void){
	s_busy=false;
}

bool hal_ws2812_iniciar(const hal_ws2812_config_t *cfg){
	hal_spi_easydma_config_t spi={0};
	s_initialized=false;
	if(cfg==0) return false;
	if(cfg->led_type!= HAL_LED_TYPE_WS2812B || cfg->data_port!=0 || cfg->count>MAX_LEDS)return false;
	if (cfg->spi_freq_hz != 4000000u) return false;
	if(cfg->data_pin<0 || cfg->data_pin>PIN_MAXIMO) return false;
	if(cfg->spi_sck_port>1u || cfg->spi_sck_pin<0 || cfg->spi_sck_pin>PIN_MAXIMO) return false;

	arrancar_cristal_hf();

	/* Linea de datos a nivel bajo (reset de la tira) y flancos rapidos */
	configurar_pin_salida(cfg->data_port, cfg->data_pin);
	configurar_pin_salida(cfg->spi_sck_port, cfg->spi_sck_pin);

	spi.instance = cfg->spi_instance;
	spi.frequency_hz = cfg->spi_freq_hz;
	spi.mode = cfg->spi_mode;
	spi.sck_port = cfg->spi_sck_port;
	spi.sck_pin = cfg->spi_sck_pin;
	spi.mosi_port = cfg->data_port;
	spi.mosi_pin = cfg->data_pin;
	spi.miso_pin = cfg->spi_miso_pin;
	spi.cs_pin = cfg->spi_cs_pin;

	s_busy=false;
	if(!hal_spi_easydma_iniciar(&spi,fin_trama))return false;
	s_initialized=true;
	return true;
}

/* 1 bit de la tira = 5 bits SPI a 4 MHz: 1 -> 11100, 0 -> 10000 */
static void codificar_byte(uint8_t valor, uint8_t *out){
	uint64_t acc=0;
	for(uint8_t i=0;i<8;i++){
		uint8_t bit=((valor >> (7-i))&1);
		acc<<=5;
		acc|= bit ? 0x1C:0x10;
	}

	out[0]=(uint8_t)(acc>>32);
	out[1]=(uint8_t)(acc>>24);
	out[2]=(uint8_t)(acc>>16);
	out[3]=(uint8_t)(acc>>8);
	out[4]=(uint8_t)(acc);
}

/* datos en RGB; la tira espera GRB */
static bool codificar(const uint8_t *datos,uint16_t size, uint8_t *out){
	uint16_t pos=0;
	if((size%3)!=0)return false;
	if((size*5)>BYTES_DATOS)return false;
	for(uint16_t i=0;i<size;i+=3){
		codificar_byte(datos[i+1],&out[pos]);
		pos+=5;
		codificar_byte(datos[i],&out[pos]);
		pos+=5;
		codificar_byte(datos[i+2],&out[pos]);
		pos+=5;
	}
	return true;
}


bool hal_ws2812_mostrar(const uint8_t *datos,uint16_t size){
	uint16_t tamanyo_datos;
	if (!s_initialized || datos==0 || s_busy || hal_spi_easydma_busy())return false;
	tamanyo_datos = size*5;
	if(!codificar(datos,size,s_dma_buffer))return false;
	memset(&s_dma_buffer[tamanyo_datos], 0, BYTES_RESET);
	s_busy = true;
	if(!hal_spi_easydma_transmitir(s_dma_buffer,tamanyo_datos+BYTES_RESET)){
		s_busy=false;
		return false;
	}
	return true;
}

bool hal_ws2812_ocupado(void){
	return s_busy;
}
#endif
