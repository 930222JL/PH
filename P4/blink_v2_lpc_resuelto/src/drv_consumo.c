#include "drv_consumo.h"
#include "hal_consumo.h"
#include "svc_diagnostico.h"
#include <stdint.h>
#include "drv_leds.h"
#include "board.h" 

static uint32_t leds[LEDS_NUMBER]=LEDS_LIST;
static volatile uint32_t monitor;

void drv_consumo_iniciar(void){
	monitor= svc_diagnostico_reservar();
	hal_consumo_iniciar();
}
	
void drv_consumo_esperar(void){
	hal_consumo_esperar();
}
	
void drv_consumo_dormir(void){
	for(uint16_t i=0;i<LEDS_NUMBER;i++){
		drv_led_establecer(leds[i],LED_OFF);
	}
	hal_consumo_dormir();
}