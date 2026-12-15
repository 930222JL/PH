#ifndef APP_LED_RACE_H
#define APP_LED_RACE_H

#include "rt_evento_t.h"
#include <stdint.h>
	
void app_led_race_inicializar(void);

void app_led_race_seleccion_jugadores(void);

void app_led_race_velocidades_coches(void);

void app_encender_tira(void);

void app_led_race_iniciar_juego(void);

void app_led_race_actualizar(EVENTO_T ID_evento, uint32_t auxData);

#endif
