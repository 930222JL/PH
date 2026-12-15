#include "rt_GE.h"
#include "svc_GE.h"
#include "svc_alarmas.h"
#include "rt_fifo.h"
#include "rt_evento_t.h"
#include "drv_consumo.h"
#include "drv_watchdog.h"
#include "drv_monitor.h"
#include "board.h"
#include <stddef.h>

#define rt_GE_MAX_SUSCRITOS 4

/* Entrada en la tabla de suscripciones: funcion callback y su prioridad */
typedef struct{
	svc_GE_callback_t f;
	uint8_t prioridad;
} suscripcion_t;

/* Matriz bidimensional [Tipo de Evento][Suscriptor] */
static volatile suscripcion_t suscripciones[EVENT_TYPES][rt_GE_MAX_SUSCRITOS];
static uint16_t total_eventos[EVENT_TYPES];
static uint32_t total;
static uint16_t total_eventos_svc[EVENT_TYPES];
static uint32_t total_svc;

/* Bloquea el sistema encendiendo el monitor 4 en caso de desbordar suscriptores */
static void overflow(){
	drv_monitor_marcar(MONITOR4);
	while(1);
}

/* Limpia la tabla de suscripciones y registra el propio gestor para eventos de actividad */
void rt_GE_iniciar(void){
	for(uint8_t i=0;i<EVENT_TYPES;i++){
			for(uint8_t j=0;j<rt_GE_MAX_SUSCRITOS;j++){
				suscripciones[i][j].f=NULL;
				suscripciones[i][j].prioridad=0;
			}
			total_eventos[i]=0;
			total_eventos_svc[i]=0;
	}
	total=0;
	total_svc=0;
	svc_GE_suscribir(ev_PULSAR_BOTON,0,rt_GE_actualizar);
}

/* Bucle infinito principal (planificador cooperativo dirigido por eventos) */
void rt_GE_lanzador(void){
	EVENTO_T id;
	uint32_t data;
	Tiempo_us_t t;
	/* Programa alarma inicial de inactividad a 5 segundos */
	svc_alarma_activar(svc_alarma_codificar(false,5000,0),ev_INACTIVIDAD,0);
	svc_GE_suscribir(ev_ALIMENTAR,0,drv_watchdog_alimentar);
	svc_alarma_activar(svc_alarma_codificar(true,50,0),ev_ALIMENTAR,0);
	
	while(1){
		/* Extrae el siguiente evento de la cola FIFO */
		if(rt_FIFO_extraer(&id,&data,&t)){
			/* Notifica a todos los modulos suscritos a ese evento */
			for(uint8_t i=0;i<rt_GE_MAX_SUSCRITOS;i++){
				svc_GE_callback_t f=suscripciones[id][i].f;
				total++;
				total_eventos[id]++;
				if(f==NULL) break;
				f(id,data);
			}
				/* Refresca el watchdog tras procesar actividad */
		}else{
			/* Si no hay eventos pendientes, pone la CPU en modo espera (WFI) */
			drv_consumo_esperar();
		}
	}
}

/* Gestiona el temporizador de inactividad y el paso a modo dormir profundo */
void rt_GE_actualizar(EVENTO_T ID_evento, uint32_t auxiliar){
	switch(ID_evento){
		case ev_INACTIVIDAD:
			drv_consumo_dormir();
		default:
			/* Rearma la alarma de inactividad a 10 segundos */
			svc_alarma_activar(svc_alarma_codificar(false,5000,0),ev_INACTIVIDAD,0);
	}
}

uint32_t rt_GE_estadisticas(EVENTO_T ID_evento){
	if(ID_evento==ev_VOID)return total;
	if(ID_evento<EVENT_TYPES)return (uint32_t) total_eventos[ID_evento];
	return 0;
}

//Modulo svc

/* Suscribe un callback a un evento, insertandolo ordenado por prioridad (menor numero = mayor prioridad) */
void svc_GE_suscribir(EVENTO_T ID_evento, uint8_t prioridad, svc_GE_callback_t f_callback){
	if(ID_evento == ev_VOID || ID_evento >= EVENT_TYPES || f_callback == 0) return;
	uint8_t n=0;
	/* Busca el final de la lista y evita suscripciones duplicadas */
	while(n<rt_GE_MAX_SUSCRITOS && suscripciones[ID_evento][n].f!=NULL){
		if(suscripciones[ID_evento][n].f==f_callback)return;
		n++;
	}
	if(n==rt_GE_MAX_SUSCRITOS) overflow();
	uint8_t i=n;

	/* Desplaza elementos para mantener el orden por prioridad */
	while(i>0 && suscripciones[ID_evento][i].prioridad>prioridad){
		suscripciones[ID_evento][i]=suscripciones[ID_evento][i-1];
		i--;
	}
	suscripciones[ID_evento][i].prioridad=prioridad;
	suscripciones[ID_evento][i].f=f_callback;
	total_eventos_svc[ID_evento]++;
	total_svc++;
}

/* Elimina una suscripcion y compacta el array hacia la izquierda para no dejar huecos */
void svc_GE_cancelar(EVENTO_T ID_evento, svc_GE_callback_t f_callback){
	if(ID_evento == ev_VOID || ID_evento >= EVENT_TYPES || f_callback == 0) return;
	uint8_t n=0;
	while(n<rt_GE_MAX_SUSCRITOS && suscripciones[ID_evento][n].f!=f_callback){
		n++;
	}
	if(n==rt_GE_MAX_SUSCRITOS)return;
	
	total_eventos_svc[ID_evento]--;
	total_svc--;
	
	while(n<rt_GE_MAX_SUSCRITOS && suscripciones[ID_evento][n].f!=NULL){
		suscripciones[ID_evento][n]=suscripciones[ID_evento][n+1];
		n++;
	}
}

uint32_t svc_GE_estadisticas(EVENTO_T ID_evento){
	if(ID_evento==ev_VOID)return total_svc;
	if(ID_evento<EVENT_TYPES)return (uint32_t) total_eventos_svc[ID_evento];
	return 0;
}
