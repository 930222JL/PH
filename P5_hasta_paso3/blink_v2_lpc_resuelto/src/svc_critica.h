/* *****************************************************************************
 * svc_critica.h: servicio de secciones criticas (exclusion mutua con las IRQ).
 *
 * Uso:
 *     svc_critica_t sc = svc_critica_entrar();
 *     ... acceso a datos compartidos entre thread e IRQ (lo minimo posible) ...
 *     svc_critica_salir(sc);
 *
 * REGLA DE ORO: al salir se RESTAURA el estado que habia al entrar, no se
 * habilitan las IRQ "a ciegas". Asi las secciones criticas se pueden anidar
 * (p.e. rt_FIFO_encolar llamado desde una IRQ, o desde un callback que ya esta
 * dentro de otra seccion critica) y es seguro llamarlas desde modo handler.
 *
 * Implementada sobre hal_irq (PRIMASK en nRF52840, CPSR.I en LPC2105), por lo
 * que no contiene codigo dependiente de la plataforma. Si se implementan las
 * llamadas al sistema (nRF Opcional 1, SVC #10 y #11) solo hay que cambiar el
 * cuerpo de estas dos funciones: nadie mas se entera.
 * ****************************************************************************/
#ifndef SVC_CRITICA_H
#define SVC_CRITICA_H

#include <stdint.h>

/* Estado de las IRQ guardado al entrar (opaco para quien llama) */
typedef uint32_t svc_critica_t;

/* Deshabilita las IRQ y devuelve el estado previo, que hay que pasar a salir() */
svc_critica_t svc_critica_entrar(void);

/* Restaura el estado de las IRQ que habia al entrar */
void svc_critica_salir(svc_critica_t estado);

#endif /* SVC_CRITICA_H */
