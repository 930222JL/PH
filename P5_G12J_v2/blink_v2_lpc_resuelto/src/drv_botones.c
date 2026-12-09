#include "hal_ext_int.h"
#include "hal_gpio.h"
#include "drv_botones.h"
#include "rt_fifo.h"
#include "rt_evento_t.h"
#include "svc_GE.h"
#include "svc_alarmas.h"
#include "board.h"
#include <stdbool.h>
#include <stdint.h>

#define TIEMPO_FIN 300

typedef struct{
	uint32_t pin;
	bool pulsado;
	bool interrupciones;
	bool salida;
	uint8_t canal;
} boton;

static void (*f_cb)(EVENTO_T ID_evento,uint32_t auxData);	// Callback para encolar eventos en FIFO 
static volatile boton botones[BUTTONS_NUMBER];
static uint32_t pines[BUTTONS_NUMBER]=BUTTONS_LIST;
static volatile uint16_t tiempo_pulsado[BUTTONS_NUMBER];

/* Inicializa las estructuras de los botones, la HAL de interrupciones y se suscribe a eventos. */
void drv_botones_iniciar(void (*cb_a_llamar)(EVENTO_T ID_evento,uint32_t auxData)){
	f_cb=cb_a_llamar;
	hal_ext_int_iniciar(drv_botones_pulsar_boton);
	for(uint8_t i=0;i<BUTTONS_NUMBER;i++){
		botones[i].pin=pines[i];
	}
	for(uint8_t i=0;i<BUTTONS_NUMBER;i++){
		botones[i].pulsado=false;
		botones[i].interrupciones=true;
		botones[i].salida=false;
		hal_gpio_config_boton(botones[i].pin);
		botones[i].canal=hal_ext_int_config_pin(botones[i].pin);
	}
	svc_GE_suscribir(ev_PULSAR_BOTON,0,drv_botones_actualizar);
	svc_GE_suscribir(ev_BOTON_MUESTREO,0,drv_botones_actualizar);
	svc_GE_suscribir(ev_BOTON_REBOTES,0,drv_botones_actualizar);
}

/* Callback ejecutado desde la ISR cuando se pulsa un boton: deshabilita su IRQ y encola el evento. */
void drv_botones_pulsar_boton(uint32_t canal){
	for(uint8_t i=0;i<BUTTONS_NUMBER;i++){
		if(botones[i].canal==canal){
			hal_ext_int_deshabilitar(botones[i].canal);
			botones[i].pulsado=true;
			f_cb(ev_PULSAR_BOTON,i+1);
		}
	}
}

/* Maquina de estados anti-rebote ejecutada en contexto de usuario desde el gestor de eventos. */
void drv_botones_actualizar(EVENTO_T ID_evento,uint32_t auxData){
	switch(ID_evento){
		case ev_PULSAR_BOTON:
			/* Inicia el retardo de muestreo (10 ms) para filtrar rebotes iniciales */
			for(uint8_t i=0;i<BUTTONS_NUMBER;i++){
				if(botones[i].pulsado && botones[i].interrupciones){
					botones[i].interrupciones=false;
					tiempo_pulsado[i]=0;
					svc_alarma_activar(svc_alarma_codificar(false,10,0),ev_BOTON_MUESTREO,0);
				}
			}
			break;
		
		case ev_BOTON_MUESTREO:
			/* Comprueba periodicamente si el boton sigue presionado o ya se solto */
			for(uint8_t i=0;i<BUTTONS_NUMBER;i++){
				if(botones[i].pulsado && !botones[i].interrupciones && !botones[i].salida){
					/* ARREGLO: en el nRF los botones son activos a nivel BAJO (pull-up,
					 * BUTTONS_ACTIVE_STATE 0). Antes se miraba hal_gpio_leer()!=0, que
					 * solo vale para el LPC (activo a nivel alto), y en el nRF se
					 * tomaba "suelto" como "pulsado" y al reves. */
					if(hal_gpio_leer(botones[i].pin) == BUTTONS_ACTIVE_STATE){
						/* Sigue pulsado: reprograma muestreo cada 10 ms */
						tiempo_pulsado[i]++;
						if(tiempo_pulsado[i]==TIEMPO_FIN) rt_FIFO_encolar(ev_INACTIVIDAD,0);
						svc_alarma_activar(svc_alarma_codificar(false,10,0),ev_BOTON_MUESTREO,0);
					}else{
						/* Se ha soltado: espera 10 ms por rebotes de liberacion */;
						botones[i].salida=true;
						svc_alarma_activar(svc_alarma_codificar(false,10,0),ev_BOTON_REBOTES,0);
					}
				}
			}
			break;
			
		case ev_BOTON_REBOTES:
			/* Finalizado el tiempo de estabilizacion, resetea estado y reactiva la interrupcion */
			for(uint8_t i=0;i<BUTTONS_NUMBER;i++){
				if(botones[i].salida){
					botones[i].salida=false;
					botones[i].pulsado=false;
					botones[i].interrupciones=true;
					hal_ext_int_habilitar(botones[i].canal);
				}
			}
			break;
		
		default:
			break;
	}
}



		
			
			
