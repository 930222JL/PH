#include "hal_irq.h"
#include "board.h"

/* Lee y devuelve el valor actual del registro CPSR. */
uint32_t hal_irq_estado(void){
	return VICIntEnable;
}

/* Pone a 1 el bit I (0x80) del CPSR para enmascarar (desactivar) las IRQ. */
void hal_irq_desactivar(void){
		VICIntEnClr=0xFFFFFFFF;
}

/* Restaura el registro CPSR completo al estado guardado previamente. */
void hal_irq_activar(uint32_t estado){
	VICIntEnClr=0xFFFFFFFF;
	VICIntEnable=estado;
}
