#if defined(RELEASE) || defined(DEBUG)
#include "hal_spi_easydma.h"
#include "hal_ws2812.h"
#include <nrf.h>
#include <string.h>

#define MAX_LEDS 162
#define BYTES_LED 15
#define BYTES_RESET 160
#define BYTES_DATOS (MAX_LEDS*BYTES_LED)
#define BYTES_FRAME (BYTES_DATOS+BYTES_RESET)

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
