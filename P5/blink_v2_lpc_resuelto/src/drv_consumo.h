#ifndef DRV_CONSUMO_H
#define DRV_CONSUMO_H
#include <stdint.h>

void drv_consumo_iniciar(uint8_t tamanyo);
	
void drv_consumo_esperar(void);
	
void drv_consumo_dormir(void);

#endif
