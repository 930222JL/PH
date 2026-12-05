#include "drv_ws2812.h"
#include "rt_GE.h"
#include "svc_GE.h"
#include "app_led_race.h"
#include "rt_evento_t.h"
#include "drv_consumo.h"
#include "drv_tiempo.h"
#include "svc_alarmas.h"

#ifdef DEBUG

#define NUM_LEDS 5
#define MAX_JUGADORES 4
#define NUM_COLORES 7
#define PERIODO_ACTUALIZACION 100

typedef enum {
		BLANCO=0,     
    AMARILLO=1, 
    MORADO=2,       
    AZUL=3,
		NARANJA=4,
		ROJO=5,
		VERDE=6,
}color;

typedef enum{
	NORMAL=4,
	LENTO=8,
	RAPIDO=2,
} velocidad;

typedef struct{
	uint8_t r,g,b;
} rgb;

typedef struct{
	uint8_t boton,fin,tiempo;
	color coche;
}jugador;

typedef struct{
	uint8_t led;
	velocidad v;
} velocidad_led;

const velocidad_led velocidades_circuito1[19]={
	{3,LENTO},{7,NORMAL},{11,RAPIDO},{15,NORMAL},{17,RAPIDO},{19,NORMAL},{20,LENTO},{25,NORMAL},{29,LENTO},{33,NORMAL},{38,LENTO},{45,NORMAL},{47,RAPIDO},{53,NORMAL},
	{64,LENTO},{67,NORMAL},{72,NORMAL},{76,LENTO},{80,NORMAL},
};

const velocidad_led velocidades_circuito2[24]={
	{8,LENTO},{15,NORMAL},{27,LENTO},{34,NORMAL},{36,LENTO},{42,NORMAL},{44,LENTO},{46,NORMAL},{51,LENTO},{58,NORMAL},{62,LENTO},{67,NORMAL},{70,RAPIDO},{78,LENTO},
	{92,NORMAL},{96,LENTO},{102,RAPIDO},{110,NORMAL},{118,LENTO},{126,NORMAL},{136,LENTO},{142,NORMAL},{154,LENTO},{157,NORMAL},
};

const rgb colores[NUM_COLORES]={
	{0,0,0}, {255,255,0}, {128,0,128}, {0,0,255},
	{255,165,0}, {255,0,0}, {0,128,0}
};

static uint8_t circuito[NUM_LEDS];
static volatile jugador jugadores[MAX_JUGADORES];
static volatile uint8_t num_jugadores=0;
	
void app_led_race_inicializar(void){
	for(uint8_t i=0;i<NUM_LEDS;i++){
		circuito[i]=0;
	}
	drv_ledstrip_iniciar(NUM_LEDS);
}

void anyadir_jugador(EVENTO_T ID_evento, uint32_t auxData){
	for(uint8_t i=0; i<num_jugadores;i++){
		if(jugadores[i].boton==auxData)return;
	}
	if(ID_evento==ev_PULSAR_BOTON){
		jugadores[num_jugadores].boton=auxData;
		jugadores[num_jugadores].coche=auxData+1;
		jugadores[num_jugadores].fin=4;
		jugadores[num_jugadores].tiempo=0;
		drv_ledstrip_pintar_tira(jugadores[num_jugadores].coche);
		num_jugadores++;
		svc_alarma_activar(svc_alarma_codificar(false,3000,0),ev_FIN_ESPERA,0);
	}
}

void mostrar_jugadores(EVENTO_T ID_evento, uint32_t auxData){
	switch(ID_evento){
		case ev_JUGADOR_MOSTRAR:
			drv_ledstrip_pintar_tira(jugadores[auxData].coche);
			svc_alarma_activar(svc_alarma_codificar(false,1000,0),ev_JUGADOR_MOSTRADO,auxData);
			break;
		case ev_JUGADOR_MOSTRADO:
			drv_ledstrip_pintar_tira(BLANCO);
			if(auxData<num_jugadores){
				svc_alarma_activar(svc_alarma_codificar(false,500,0),ev_JUGADOR_MOSTRAR,auxData+1);
			}else{
				svc_GE_cancelar(ev_JUGADOR_MOSTRAR,mostrar_jugadores);
				svc_GE_cancelar(ev_JUGADOR_MOSTRADO,mostrar_jugadores);
			}
			break;
		default: 
			break;
	}
}

void empezar_juego(EVENTO_T ID_evento,uint32_t auxData){
	if(ID_evento==ev_FIN_ESPERA){
		svc_GE_suscribir(ev_JUGADOR_MOSTRAR,0,mostrar_jugadores);
		svc_GE_suscribir(ev_JUGADOR_MOSTRADO,0,mostrar_jugadores);
		svc_alarma_activar(svc_alarma_codificar(false,10,0),ev_JUGADOR_MOSTRAR,0);
	}
}

void app_led_race_seleccion_jugadores(void){
	for(uint8_t i=1;i<NUM_COLORES;i++){
		drv_ledstrip_asignar_color(i,colores[i].r,colores[i].g, colores[i].b);
	}
	svc_GE_suscribir(ev_PULSAR_BOTON,3,anyadir_jugador);
	svc_GE_suscribir(ev_FIN_ESPERA,0,empezar_juego);
	svc_alarma_activar(svc_alarma_codificar(false,3000,0),ev_FIN_ESPERA,0);
	rt_GE_lanzador();
}

void actualizar_velocidad(EVENTO_T ID_evento,uint32_t auxData){
	if(ID_evento==ev_PULSAR_BOTON && auxData<num_jugadores){
		jugadores[auxData].tiempo++;
	}
}

void avanzar_fotograma(EVENTO_T ID_evento, uint32_t auxData){
	if(ID_evento==ev_AVANZAR_FOTOGRAMA){
		for(uint16_t i=0;i<num_jugadores;i++){
			jugadores[i].tiempo++;
			if(jugadores[i].tiempo>=jugadores[i].fin){
				jugadores[i].tiempo=0;
				for(uint8_t j=0;j<NUM_LEDS;j++){
					if(circuito[j]==jugadores[i].coche){
						circuito[j]=0;
						uint8_t pos;
						if(j+1<NUM_LEDS){
							pos=j+1;
							circuito[pos]=jugadores[i].coche;
						}else{
							pos=0;
							circuito[pos]=jugadores[i].coche;
						}
						for(uint16_t k=0;k<19;k++){
							if(velocidades_circuito1[k].led==pos){
								jugadores[i].fin=velocidades_circuito1[k].v;
								break;
							}
						}
						break;
					}
				}
			}
		}
		drv_ledstrip_mostrar(circuito,NUM_LEDS);
	}
}

void app_led_race_velocidades_coches(void){
	num_jugadores=1;
	drv_ledstrip_asignar_color(AMARILLO,colores[AMARILLO].r,colores[AMARILLO].g,colores[AMARILLO].b);
	jugadores[0].boton=1;
	jugadores[0].coche=AMARILLO;
	jugadores[0].fin=NORMAL;
	jugadores[0].tiempo=0;
	circuito[0]=jugadores[0].coche;
	svc_GE_suscribir(ev_AVANZAR_FOTOGRAMA,0,avanzar_fotograma);
	svc_GE_suscribir(ev_PULSAR_BOTON,0,actualizar_velocidad);
	svc_alarma_activar(svc_alarma_codificar(true,PERIODO_ACTUALIZACION,0),ev_AVANZAR_FOTOGRAMA,0);
	rt_GE_lanzador();
}
<<<<<<< HEAD

void app_encender_tira(void){
	drv_ledstrip_asignar_color(ROJO,colores[ROJO].r,colores[ROJO].g,colores[ROJO].b);
	drv_ledstrip_pintar_tira(ROJO);
}

#else

#define NUM_LEDS 5
#define MAX_JUGADORES 4
#define NUM_COLORES 8
#define PERIODO_ACTUALIZACION 25

typedef enum {
		BLANCO=0,     
    AMARILLO=1, 
    MORADO=2,       
    AZUL=3,
		NARANJA=4,
		ROJO=5,
		VERDE=6,
		ROSA=7,
}color;

typedef enum{
	NORMAL=4,
	LENTO=8,
	RAPIDO=2,
} velocidad;

typedef struct{
	uint8_t r,g,b;
} rgb;

typedef struct{
	uint8_t boton,pos,vuelta;
	color coche;
}jugador;

typedef struct{
	uint8_t led;
	velocidad v;
} velocidad_led;

const velocidad_led velocidades_circuito1[19]={
	{3,LENTO},{7,NORMAL},{11,RAPIDO},{15,NORMAL},{17,RAPIDO},{19,NORMAL},{20,LENTO},{25,NORMAL},{29,LENTO},{33,NORMAL},{38,LENTO},{45,NORMAL},{47,RAPIDO},{53,NORMAL},
	{64,LENTO},{67,NORMAL},{72,NORMAL},{76,LENTO},{80,NORMAL},
};

const velocidad_led velocidades_circuito2[24]={
	{8,LENTO},{15,NORMAL},{27,LENTO},{34,NORMAL},{36,LENTO},{42,NORMAL},{44,LENTO},{46,NORMAL},{51,LENTO},{58,NORMAL},{62,LENTO},{67,NORMAL},{70,RAPIDO},{78,LENTO},
	{92,NORMAL},{96,LENTO},{102,RAPIDO},{110,NORMAL},{118,LENTO},{126,NORMAL},{136,LENTO},{142,NORMAL},{154,LENTO},{157,NORMAL},
};

const rgb colores[NUM_COLORES]={
	{0,0,0}, {255,255,0}, {128,0,128}, {0,0,255},
	{255,165,0}, {255,0,0}, {0,128,0}, {255,192,203},
};

static uint8_t circuito[NUM_LEDS];
static volatile jugador jugadores[MAX_JUGADORES];
static volatile uint8_t num_jugadores=0;

void app_led_race_inicializar(void){
	for(uint8_t i=0;i<NUM_LEDS;i++){
		circuito[i]=0;
	}
	drv_ledstrip_iniciar(NUM_LEDS);
}

void actualizar_posicion(EVENTO_T ID_evento,uint32_t auxData){
	if(ID_evento==ev_PULSAR_BOTON && auxData<num_jugadores+1){
		for(uint8_t i=0;i<num_jugadores;i++){
			if(jugadores[i].boton==auxData){
				jugadores[i].pos++;
				break;
			}
		}
	}
}

void anyadir_jugador(EVENTO_T ID_evento,uint32_t auxData){
	if(ID_evento==ev_PULSAR_BOTON){
		for(uint8_t i=0; i<num_jugadores;i++){
			if(jugadores[i].boton==auxData)return;
		}
		if(num_jugadores<MAX_JUGADORES)app_led_race_actualizar(ev_ANYADIR_JUGADOR,auxData);
	}
}

void app_led_race_actualizar(EVENTO_T ID_evento, uint32_t auxData){
	switch(ID_evento){
		case ev_ANYADIR_JUGADOR:
			jugadores[num_jugadores].boton=auxData;
			jugadores[num_jugadores].coche=auxData+1;
			jugadores[num_jugadores].pos=0;
			jugadores[num_jugadores].vuelta=0;
			drv_ledstrip_pintar_tira(jugadores[num_jugadores].coche);
			num_jugadores++;
			svc_alarma_activar(svc_alarma_codificar(false,3000,0),ev_INICIO,0);
			break;
		case ev_INICIO:
			svc_GE_cancelar(ev_PULSAR_BOTON,anyadir_jugador);
			drv_ledstrip_pintar_tira(BLANCO);
			svc_alarma_activar(svc_alarma_codificar(false,1000,0),ev_ENCENDER_SEMAFORO,0);
			break;
		case ev_ENCENDER_SEMAFORO:
			if(auxData>=3){
				app_led_race_actualizar(ev_CARRERA_INICIO,0);
			}else{
				drv_ledstrip_pintar_tira(ROJO);
				svc_alarma_activar(svc_alarma_codificar(false,500,0),ev_APAGAR_SEMAFORO,auxData+1);
			}
			break;
		case ev_APAGAR_SEMAFORO:
			drv_ledstrip_pintar_tira(BLANCO);
			svc_alarma_activar(svc_alarma_codificar(false,500,0),ev_ENCENDER_SEMAFORO,auxData);
			break;
		case ev_CARRERA_INICIO:
			svc_GE_suscribir(ev_PULSAR_BOTON,0,actualizar_posicion);
			svc_alarma_activar(svc_alarma_codificar(true,PERIODO_ACTUALIZACION,0),ev_AVANZAR_FOTOGRAMA,0);
			break;
		case ev_FIN_CARRERA:
			svc_alarma_activar(svc_alarma_codificar(false,0,0),ev_AVANZAR_FOTOGRAMA,0);
			drv_ledstrip_pintar_tira(jugadores[auxData].coche);
	}
}

void avanzar_fotograma(EVENTO_T ID_evento, uint32_t auxData){
	if(ID_evento==ev_AVANZAR_FOTOGRAMA){
		for(uint16_t i=0;i<NUM_LEDS;i++){
			circuito[i]=0;
		}
		for(uint8_t i=0;i<num_jugadores;i++){
			if(jugadores[i].pos>=NUM_LEDS){
				jugadores[i].pos=0; 
				jugadores[i].vuelta++;
			}
			if(jugadores[i].vuelta>=2){
				app_led_race_actualizar(ev_FIN_CARRERA,i);
			}
			if(circuito[jugadores[i].pos]==0){
				circuito[jugadores[i].pos]=jugadores[i].coche;
			}else{
				circuito[jugadores[i].pos]=ROSA;
			}
		}
		drv_ledstrip_mostrar(circuito,NUM_LEDS);
	}
}	

void app_led_race_iniciar_juego(void){
	for(uint8_t i=1;i<NUM_COLORES;i++){
		drv_ledstrip_asignar_color(i,colores[i].r,colores[i].g, colores[i].b);
	}
	svc_GE_suscribir(ev_PULSAR_BOTON,3,anyadir_jugador);
	svc_GE_suscribir(ev_AVANZAR_FOTOGRAMA,0,avanzar_fotograma);
	svc_GE_suscribir(ev_INICIO,0,app_led_race_actualizar);
	svc_GE_suscribir(ev_ENCENDER_SEMAFORO,0,app_led_race_actualizar);
	svc_GE_suscribir(ev_APAGAR_SEMAFORO,0,app_led_race_actualizar);
	svc_alarma_activar(svc_alarma_codificar(false,3000,0),ev_INACTIVIDAD,0);
	rt_GE_lanzador();
}



#endif
=======
>>>>>>> 3ba2f60c88dd10b61bd667231eca36695af8669e
