/* *****************************************************************************
 * P.H.2025: main.c
 *
 * Programa principal de la práctica 2 de Proyecto Hardware.
 *
 * - Inicializa la HAL de GPIO y el driver de LEDs.
 * - Invoca a las funciones de parpadeo (blink_v1 o blink_v2) según la sesión.
 *
 * Versión de prácticas:
 *   - Sesión 1: blink_v1 -> parpadeo con retardo por bucle de instrucciones.
 *   - Sesión 2: blink_v2 -> parpadeo controlado por temporizador.
 *
 * Notas:
 *   - El identificador de LED comienza en 1 (primer LED definido en board.h).
 *   - El bucle principal no retorna (sistema embebido).
 *
 * Autores: Enrique Torrs
 * Universidad de Zaragoza
 * ****************************************************************************/


#include <stdint.h>
#include <stdbool.h>
#include <stdbool.h>
#include "board.h"

#include "hal_gpio.h"
#include "drv_leds.h"
#include "drv_tiempo.h"
#include "drv_consumo.h"
#include "drv_monitor.h"
#include "svc_alarmas.h"
#include "svc_GE.h"
#include "svc_diagnostico.h"
#include "rt_GE.h"
#include "drv_botones.h"
#include "drv_watchdog.h"
#include "rt_fifo.h"
#include "rt_fifo_test.h"
#include "app_led_race.h"

 #ifdef DEBUG

/* Constante de retardo en milisegundos */
#define RETARDO_MS 500u 		 /* ejemplo: medio segundo */
#define USAR_BLINK_V2 1
/* Prototipos */
static void blink_v1(LED_id_t id);
static void blink_v2(LED_id_t id);

static volatile uint16_t pasoBCS;

/* *****************************************************************************
 * BLINK v1: parpadeo de un LED conmutando on/off.
 * Retardo por bucle de instrucciones (busy-wait). Solo usa el driver de LEDs.
 * para realizar la primera sesión de la practica
 */
static void blink_v1(LED_id_t id) {

	drv_led_establecer(id, LED_ON);
    while (1) {
        volatile uint32_t tmo = 20000000u;  /* ajustad para vuestro reloj */
        while (tmo--) { /* nop */ }
        (void)drv_led_conmutar(id);
    }
}

/* *****************************************************************************
 * BLINK v2, parpadeo de un led conmutando on/off 
 * activacion por tiempo, usa tanto manejador del led como el del tiempo
 * para realizar en la segunda sesion de la practica, version a entregar
 */
static void blink_v2(LED_id_t id) {
    Tiempo_ms_t siguiente_activacion;	

    /* Encender LED inicial */
    drv_led_establecer(id, LED_ON);

    /* Tomar tiempo de referencia */
    siguiente_activacion = drv_tiempo_actual_ms();
	
    /* Bucle principal: conmutar con temporizador */
    while (true) {
        siguiente_activacion += RETARDO_MS;     /* calcular la siguiente activación */
        drv_tiempo_esperar_hasta_ms(siguiente_activacion);
        (void)drv_led_conmutar(id);

        /* Aquí podrían añadirse otras tareas periódicas */
    }
}

void leds_c(uint32_t id){
	drv_led_conmutar(id);
}

static void blink_v3(LED_id_t id) {
    /* Encender LED inicial */
    drv_led_establecer(id, LED_ON);

    /* Tomar tiempo de referencia */
    drv_tiempo_periodico_ms(500,leds_c,id);
	
    /* Bucle principal: conmutar con temporizador */
    while (true) {
        drv_consumo_esperar();

        /* Aquí podrían añadirse otras tareas periódicas */
    }
}

static void blink_v3_bis(LED_id_t id) {
    /* Encender LED inicial */
    drv_led_establecer(id, LED_ON);

    /* Tomar tiempo de referencia */
    drv_tiempo_periodico_ms(500,leds_c,id);
	
    /* Bucle principal: conmutar con temporizador */
		uint16_t n=0;
    while (n<20) {
				n++;
        drv_consumo_esperar();

        /* Aquí podrían añadirse otras tareas periódicas */
    }
		drv_consumo_dormir();
}

static void blink_v4(LED_id_t id) {
		EVENTO_T EV_ID_evento;
		uint32_t EV_auxData;
		Tiempo_us_t EV_TS;
		
    rt_FIFO_inicializar();
	
		/* Encender LED inicial */
    drv_led_establecer(id, LED_ON);

    /* Tomar tiempo de referencia */
    drv_tiempo_periodico_ms(500,rt_FIFO_encolar,ev_T_PERIODICO);
	
    /* Bucle principal: conmutar con temporizador */
    while (true) {
				if(rt_FIFO_extraer(&EV_ID_evento,&EV_auxData,&EV_TS)){
					if(EV_ID_evento==ev_T_PERIODICO)drv_led_conmutar(id);
				}else{
					drv_consumo_esperar();
				}

        /* Aquí podrían añadirse otras tareas periódicas */
    }
}

#if defined (LPC2105_simulador)

static volatile uint16_t counter_sequence[3]={1,3,2};

static void pulsar(EVENTO_T ID_evento,uint32_t auxData){
	if(auxData==counter_sequence[pasoBCS]){
		drv_led_establecer(counter_sequence[pasoBCS],LED_OFF);
		pasoBCS++;
		if(pasoBCS==3)pasoBCS=0;
		drv_led_establecer(counter_sequence[pasoBCS],LED_ON);
	}
}

static void bit_counter_strike(){
	rt_FIFO_inicializar();
	svc_GE_suscribir(ev_PULSAR_BOTON,0,pulsar);
	pasoBCS=0;
	drv_led_establecer(counter_sequence[pasoBCS],LED_ON);
	rt_GE_lanzador();
}

#else

static volatile uint16_t counter_sequence[4]={1,3,2,4};


static void pulsar(EVENTO_T ID_evento,uint32_t auxData){
	if(auxData==counter_sequence[pasoBCS]){
		drv_led_establecer(counter_sequence[pasoBCS],LED_OFF);
		pasoBCS++;
		if(pasoBCS==4)pasoBCS=0;
		drv_led_establecer(counter_sequence[pasoBCS],LED_ON);
	}
}

static void bit_counter_strike(){
	rt_FIFO_inicializar();
	svc_GE_suscribir(ev_PULSAR_BOTON,0,pulsar);
	pasoBCS=0;
	drv_led_establecer(counter_sequence[pasoBCS],LED_ON);
	rt_GE_lanzador();
}

#endif
/* *****************************************************************************
 * MAIN, Programa principal.
 * para la primera sesion se debe usar la funcion de blink_v1 sin temporizadores
 * para la entrega final se debe incocar blink_v2
 */
int main(void){
	uint32_t Num_Leds;

  /* Init tiempo, es un reloj que indica el tiempo desde que comenzo la ejecución */
	bool error = drv_tiempo_iniciar(); // para la sesion 2 de practica 2
	
	hal_gpio_iniciar();	// llamamos a iniciar gpio antesde que lo hagan los drivers
	
	/* Configurar LEDs (IDs válidos: 1..num_leds) */
	Num_Leds = drv_leds_iniciar();
	drv_monitor_iniciar();
	svc_diagnostico_iniciar();
	drv_consumo_iniciar(5);
	rt_GE_iniciar();
	svc_alarma_iniciar(rt_FIFO_encolar);
	drv_botones_iniciar(rt_FIFO_encolar);
	drv_watchdog_iniciar(5000);
	app_led_race_inicializar();
	
	
	
	if (Num_Leds > 0){
			/* Sesión 1: parpadeo por lazo ocupado */
			//blink_v1((LED_id_t)1);

			/* Sesión 2: temporizador (cuando esté disponible)
			 */
			//blink_v2((LED_id_t)2);
			//blink_v3((LED_id_t)3);
			//blink_v3_bis(3);
			//blink_v4((LED_id_t)4);
			//bit_counter_strike();
			//drv_watchdog_probar_bloqueo();
			//app_encender_tira();
			//app_encender_tira();
			//app_led_race_seleccion_jugadores();
			//app_led_race_velocidades_coches();
			//test();
    }

    /* En sistemas empotrados normalmente no se retorna */
    while (1) { /* idle */ }
    /* return 0; */
}

#else

int main(void){
	uint32_t Num_Leds;

  /* Init tiempo, es un reloj que indica el tiempo desde que comenzo la ejecución */
	bool error = drv_tiempo_iniciar(); // para la sesion 2 de practica 2
	
	hal_gpio_iniciar();	// llamamos a iniciar gpio antesde que lo hagan los drivers
	
	/* Configurar LEDs (IDs válidos: 1..num_leds) */
	Num_Leds = drv_leds_iniciar();
	drv_monitor_iniciar();
	svc_diagnostico_iniciar();
	drv_consumo_iniciar(5);
	rt_FIFO_inicializar();		// ARREGLO: no se llamaba (antes de que nadie encole)
	rt_GE_iniciar();
	svc_alarma_iniciar(rt_FIFO_encolar);
	drv_botones_iniciar(rt_FIFO_encolar);
	drv_watchdog_iniciar(1000);
	app_led_race_inicializar();
	
	app_led_race_iniciar_juego();	// no vuelve (rt_GE_lanzador)
}

#endif
