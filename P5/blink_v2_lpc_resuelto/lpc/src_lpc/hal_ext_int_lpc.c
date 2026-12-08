#include "hal_ext_int.h"
#include "rt_evento_t.h"
#include <LPC210x.H>
#include <stdbool.h>

#define NUM_EINT 3	// Numero de lineas de interrupcion externa soportadas 

static volatile uint32_t pin_vic[NUM_EINT]={14,15,16};	// Canales VIC para EINT0, EINT1, EINT2 
static volatile bool configurado[NUM_EINT];

static void (*f_cb)(uint32_t canal);

/* ISR para EINT0 (P0.16): deshabilita interrupcion, limpia flag y notifica al driver. */
void eint0_isr(void) __irq{
	VICIntEnClr=(1 << pin_vic[0]);
	EXTINT=(1U<<0);
	if(f_cb)f_cb(0);
	VICVectAddr=0;
}

/* ISR para EINT1 (P0.14). */
void eint1_isr(void) __irq{
	VICIntEnClr=(1 << pin_vic[1]);
	EXTINT=(1U<<1);
	if(f_cb)f_cb(1);
	VICVectAddr=0;
}

/* ISR para EINT2 (P0.15). */
void eint2_isr(void) __irq{
	VICIntEnClr=(1 << pin_vic[2]);
	EXTINT=(1U<<2);
	if(f_cb)f_cb(2);
	VICVectAddr=0;
}

/* Inicializa las 3 lineas de interrupcion externa y registra el callback. */
void hal_ext_int_iniciar(void (*f_callback_isr)(uint32_t canal)){
	f_cb=f_callback_isr;
	for(uint16_t i=0;i<NUM_EINT;i++){
		configurado[i]=false;
	}
}

/* Configura la funcion alternativa del pin (PINSEL), el slot del VIC y el despertar (EXTWAKE). */
uint8_t hal_ext_int_config_pin(uint32_t canal){
	switch(canal){
		case 16:
			VICVectAddr2=(unsigned long)eint0_isr;
			VICVectCntl2=(1<<5) | pin_vic[0];
			configurado[0]=true;
			EXTINT=(1U<<0);
			EXTWAKE|=(1U<<0);
			VICIntEnable=(1U<<pin_vic[0]);
			return 0;
		
		case 14:
			VICVectAddr3=(unsigned long)eint1_isr;
			VICVectCntl3=(1<<5) | pin_vic[1];
			configurado[1]=true;
			EXTINT=(1U<<1);
			EXTWAKE|=(1U<<1);
			VICIntEnable=(1U<<pin_vic[1]);
			return 1;
		
		case 15:
			VICVectAddr4=(unsigned long)eint2_isr;
			VICVectCntl4=(1<<5) | pin_vic[2];
			configurado[2]=true;
			EXTINT=(1U<<2);
			EXTWAKE|=(1U<<2);
			VICIntEnable=(1U<<pin_vic[2]);
			return 2;
		
		default: 
			return -1;
	}
}
/* Deshabilita la interrupcion externa en el VIC. */
void hal_ext_int_deshabilitar(uint32_t canal){
	VICIntEnClr=(1U<<pin_vic[canal]);
}
/* Limpia el flag externo y habilita la interrupcion en el VIC. */
void hal_ext_int_habilitar(uint32_t canal){
	EXTINT=(1U<<canal);
	VICIntEnable=(1U<<pin_vic[canal]);
}
