#include "drv_consumo.h"
#include "hal_consumo.h"
#include "svc_diagnostico.h"
#include "drv_ws2812.h"
#include "drv_leds.h"
#include "board.h" 

static uint32_t leds[LEDS_NUMBER]=LEDS_LIST;
static volatile uint32_t monitor;
static volatile uint8_t tamanyo_tira;

void drv_consumo_iniciar(uint8_t tamanyo){
	tamanyo_tira=tamanyo;
	monitor= svc_diagnostico_reservar();
	hal_consumo_iniciar();
}
	
void drv_consumo_esperar(void){
	hal_consumo_esperar();
}
	
void drv_consumo_dormir(void){
	for(uint8_t i=0;i<LEDS_NUMBER;i++){
		drv_led_establecer(leds[i],LED_OFF);
	}
	uint8_t tira[tamanyo_tira];
	for(uint8_t i=0; i<tamanyo_tira;i++){
		tira[i]=0;
	}
	drv_ledstrip_mostrar(tira,tamanyo_tira);
	hal_consumo_dormir();
}