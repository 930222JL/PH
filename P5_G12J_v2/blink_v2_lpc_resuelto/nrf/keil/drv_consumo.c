#include "drv_consumo.h"
#include "hal_consumo.h"
#include "drv_monitor.h"
#include "svc_diagnostico.h"
#include "drv_leds.h"
#include "drv_ws2812.h"
#include "board.h"
#include <stdint.h>

/* OJO: este es el drv_consumo.c que compila el proyecto del nRF
 * (nrf/keil/drv_consumo.c), no el de src/. */

static volatile uint32_t s_monitor;


void drv_consumo_iniciar(uint8_t tamanyo){
	(void)tamanyo;
	s_monitor=svc_diagnostico_reservar();
	hal_consumo_iniciar();
	drv_monitor_marcar(s_monitor);
}

void drv_consumo_esperar(void){
	drv_monitor_desmarcar(s_monitor);
	hal_consumo_esperar();
	drv_monitor_marcar(s_monitor);
}

void drv_consumo_dormir(void){
	/* ARREGLO: antes se entraba en System OFF con la tira encendida (la tira se
	 * queda con la ultima trama aunque el micro duerma). Se apaga todo y se
	 * espera a que la trama negra haya salido por el SPI antes de dormir. */
	for(LED_id_t id=1; id<=LEDS_NUMBER; id++){
		drv_led_establecer(id, LED_OFF);
	}
	if(drv_ledstrip_pintar_tira(0)){
		while(drv_ledstrip_ocupado()){ }
	}
	hal_consumo_dormir();	/* System OFF: se despierta (reinicia) al pulsar un boton */
}
