#include "drv_ws2812.h"
#include "rt_GE.h"
#include "svc_GE.h"
#include "rt_evento_t.h"
#include "drv_consumo.h"
#include "drv_tiempo.h"
#include "svc_alarmas.h"

#define NUM_LEDS 162
#define MAX_JUGADORES 4
#define NUM_COLORES 7
#define PERIODO_ACTUALIZACION 25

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

//Circuito (1) el de 80 leds el else el de 160 leds, lento (curvas y subidas), rapido(bajadas)
const velocidad_led velocidades_circuito[3]={
	if circuito==1{
{3,LENTO},{7,NORMAL},{11,RAPIDO},{15,NORMAL},{17,RAPIDO},{19,NORMAL},{20,LENTO},{25,NORMAL},{29,LENTO},{33,NORMAL},{38,LENTO},{45,NORMAL},{47,RAPIDO},{53,NORMAL},
{64,LENTO},{67,NORMAL},{72,NORMAL},{76,LENTO},{80,NORMAL}
}else{
	{8,LENTO},{15,NORMAL},{27,LENTO},{34,NORMAL},{36,LENTO},{42,NORMAL},{44,LENTO},{46,NORMAL},{51,LENTO},{58,NORMAL},{62,LENTO},{67,NORMAL},{70,RAPIDO},{78,LENTO},
{92,NORMAL},{96,LENTO},{102,RAPIDO},{110,NORMAL},{118,LENTO},{126,NORMAL},{136,LENTO},{142,NORMAL},{154,LENTO},{157,NORMAL}
}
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
				for(uint8_t j=0;i<NUM_LEDS;j++){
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
						for(uint16_t k=0;k<3;k++){
							if(velocidades_circuito[k].led==pos){
								jugadores[i].fin=velocidades_circuito[k].v;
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
