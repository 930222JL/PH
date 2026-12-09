#include "hal_ext_int.h"
#include "rt_evento_t.h"
#include <nrf.h>
#include <stddef.h>
#include <stdbool.h>
#define NUM_CHANNELS 8

 #define GPIOTE_PUERTO(canal) (((canal) >> 5) & 1) //compruebo el puerto (nº de pin en los 5 bits bajos, puerto en los siguientes)
 #define GPIOTE_BIT(canal) ((canal) & 0x1Fu)										//cojo el bit(bits bajos)
 
static bool canales[NUM_CHANNELS];
static void (*f_cb)(uint32_t canal);	// Callback al driver superior 

/* Inicializa el modulo GPIOTE, configura los botones de la placa y habilita su IRQ en NVIC. */
void hal_ext_int_iniciar(void (*f_callback_isr)(uint32_t canal)){
	f_cb=f_callback_isr;
	for(uint16_t i=0;i<NUM_CHANNELS;i++)canales[i]=false;
	NRF_GPIOTE->INTENCLR=0xFFFFFFFF;
	NVIC_ClearPendingIRQ(GPIOTE_IRQn);
	NVIC_EnableIRQ(GPIOTE_IRQn);
}

/* Asigna un pin a un canal GPIOTE libre y lo configura como entrada pull-up por flanco de bajada. */
uint8_t hal_ext_int_config_pin(uint32_t pin){
	uint16_t canal=0;
	while(canal<NUM_CHANNELS){
		if(!canales[canal])break;
		canal++;
	}
	if(canal==NUM_CHANNELS)return -1;
	if(canal<NUM_CHANNELS && !canales[canal]){
		NRF_GPIOTE->INTENCLR=(1<<canal);
		/* Configura el canal GPIOTE en modo Evento por flanco de bajada */
		NRF_GPIOTE->CONFIG[canal]=
			(GPIOTE_CONFIG_MODE_Event      << GPIOTE_CONFIG_MODE_Pos) |		//configura el pin como un input en IN[n]
			(GPIOTE_BIT(pin)               << GPIOTE_CONFIG_PSEL_Pos) |		//configura el bit del pint
			(GPIOTE_PUERTO(pin)            << GPIOTE_CONFIG_PORT_Pos) |		//configura el puerto del pin
			(GPIOTE_CONFIG_POLARITY_HiToLo << GPIOTE_CONFIG_POLARITY_Pos);//configura que cuando se pulse se limpie de CRL[n] i se genere evento en IN[n]
		NRF_GPIOTE->EVENTS_IN[canal]=0;
		canales[canal]=true;
		hal_ext_int_habilitar(canal);
		return canal;
	}
}

/* Deshabilita la interrupcion del canal asociado al pin indicado. */
void hal_ext_int_deshabilitar(uint32_t canal){
	NRF_GPIOTE->INTENCLR=(1<<canal);
}

/* Limpia eventos previos y habilita la interrupcion del canal asociado al pin. */
void hal_ext_int_habilitar(uint32_t canal){
	NRF_GPIOTE->EVENTS_IN[canal]=0;
	NRF_GPIOTE->INTENSET=(1<<canal);
}

/* Rutina de atencion a la interrupcion (ISR) compartida por todos los canales GPIOTE. */
void GPIOTE_IRQHandler(void){
	for(uint16_t i=0;i<NUM_CHANNELS;i++){
		/* Comprueba si el canal i genero evento y tiene su interrupcion habilitada */
		if(NRF_GPIOTE->EVENTS_IN[i] && (NRF_GPIOTE->INTENSET &(1<<i))){
			NRF_GPIOTE->EVENTS_IN[i]=0;
			if(canales[i] && f_cb!=NULL) f_cb(i);
		}
	}
}

