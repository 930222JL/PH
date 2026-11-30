#include "drv_watchdog.h"
#include "hal_wdt.h"
#include "svc_critica.h"

/* Alimentar el watchdog no puede ser interrumpido (LPC: 0xAA, 0x55 consecutivos; manual
 * LPC 4.3). Se hace en seccion critica y, al salir, se restaura el estado que tenian
 * las IRQ. Tambien en iniciar(): hal_wdt_iniciar alimenta por primera vez al arrancar. */
void drv_watchdog_iniciar(uint32_t timeout_ms){
	svc_critica_t sc = svc_critica_entrar();
	hal_wdt_iniciar(timeout_ms);
	svc_critica_salir(sc);
}

void drv_watchdog_alimentar(void){
	svc_critica_t sc = svc_critica_entrar();
	hal_wdt_alimentar();
	svc_critica_salir(sc);
}

void drv_watchdog_probar_bloqueo(void){
	while(1){ /* no se alimenta: el watchdog debe resetear el sistema */ }
}
