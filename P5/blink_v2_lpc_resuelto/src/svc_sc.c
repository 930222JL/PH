#include "svc_sc.h"
#include "hal_irq.h"
#include <stdbool.h>

uint32_t svc_sc_entrar(void){
	uint32_t estado=hal_irq_estado();
	hal_irq_desactivar();
	return estado;
}

void svc_sc_salir(uint32_t estado){
	hal_irq_activar(estado);
}
