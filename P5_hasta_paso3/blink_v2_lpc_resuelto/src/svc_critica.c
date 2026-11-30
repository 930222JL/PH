/* *****************************************************************************
 * svc_critica.c: ver svc_critica.h
 * ****************************************************************************/
#include "svc_critica.h"
#include "hal_irq.h"

/* Guarda el estado actual de las IRQ y las deshabilita.
 * Leer el estado ANTES de deshabilitar es correcto: si una IRQ entra entre las
 * dos operaciones, al volver el estado sigue siendo el mismo. */
svc_critica_t svc_critica_entrar(void){
	svc_critica_t estado = hal_irq_estado();
	hal_irq_desactivar();
	return estado;
}

/* Restaura el estado guardado: si al entrar las IRQ ya estaban deshabilitadas,
 * siguen deshabilitadas al salir. */
void svc_critica_salir(svc_critica_t estado){
	hal_irq_activar(estado);
}
