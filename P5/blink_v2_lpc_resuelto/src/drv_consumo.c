#include "drv_consumo.h"
#include "hal_consumo.h"
#include "svc_diagnostico.h"
#include "drv_ws2812.h"
#include "drv_leds.h"
#include "board.h" 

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
	/* La tira guarda la ultima trama aunque el micro duerma: antes de dormir
	 * se apagan los LEDs de la placa (ids 1..LEDS_NUMBER) y se pinta la tira
	 * de negro, esperando a que la trama haya salido. */
	for(LED_id_t id=1; id<=LEDS_NUMBER; id++){
		drv_led_establecer(id, LED_OFF);
	}
	if(drv_ledstrip_pintar_tira(0)){
		while(drv_ledstrip_ocupado()){ }
	}
	hal_consumo_dormir();
}
