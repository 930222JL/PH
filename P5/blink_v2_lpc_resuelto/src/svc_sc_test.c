#include "svc_sc_test.h"
#include "svc_sc.h"
#include "hal_irq.h"
#include <stdint.h>

bool svc_sc_test(void){
	#if defined(LPC2105_simulador)
	uint32_t estado_svc=svc_sc_entrar();
	if(hal_irq_estado()!=0x00000000) return false;
	svc_sc_salir(estado_svc);
	if(hal_irq_estado()!=estado_svc)return false;
	return true;
	#else
	uint32_t estado_svc=svc_sc_entrar();
	if(hal_irq_estado()!=0x00000001) return false;
	svc_sc_salir(estado_svc);
	if(hal_irq_estado()!=estado_svc)return false;
	return true;
	#endif
}
