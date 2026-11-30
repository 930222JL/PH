#ifndef DRV_LEDSTRIP_TEST_H
#define DRV_LEDSTRIP_TEST_H
#include <stdint.h>

/* Pruebas automaticas del driver de la tira (paleta, brillo, fotograma, envios
 * simultaneos). Solo existen con el HAL simulado: compilar con LEDSTRIP_TX=3
 * (target Test). Devuelve 1 si todo es correcto; si no, 0 y
 * drv_ledstrip_test_fallo contiene la linea del primer fallo. */
uint32_t drv_ledstrip_probar(void);
extern volatile uint32_t drv_ledstrip_test_fallo;

#endif
