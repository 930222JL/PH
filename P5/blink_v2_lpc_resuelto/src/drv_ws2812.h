#ifndef DRV_WS2812_H
#define DRV_WS2812_H

#include <stdbool.h>
#include <stdint.h>

unsigned int drv_ledstrip_iniciar(uint16_t nLeds);

bool drv_ledstrip_asignar_color(uint8_t i, uint8_t r, uint8_t g, uint8_t b);

bool drv_ledstrip_mostrar_pintar_tira(uint8_t index);

bool drv_ledstrip_mostrar(uint8_t *datos,size_t size);

bool drv_ledstrip_ocupado(void);

#endif
