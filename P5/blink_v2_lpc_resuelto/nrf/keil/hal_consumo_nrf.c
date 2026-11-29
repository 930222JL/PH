#include <nrf.h>
#include "hal_consumo.h"

void hal_consumo_iniciar(void){}
	
void hal_consumo_esperar(void){
	__wfi();
}
	
void hal_consumo_dormir(void){
	NRF_POWER->SYSTEMOFF=POWER_SYSTEMOFF_SYSTEMOFF_Enter;
	
	while(1){
		__wfe();
	}
}
