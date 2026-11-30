/* *****************************************************************************
 * demo_ledstrip.c: demostracion de la tira (pasos 2 y 3 de la P5). Ver .h
 * Es codigo de comprobacion: se puede borrar sin afectar al resto del proyecto.
 * ****************************************************************************/
#include "demo_ledstrip.h"
#include "drv_ledstrip.h"
#include "rt_evento_t.h"
#include "rt_GE.h"
#include "rt_fifo.h"
#include "svc_GE.h"
#include "svc_alarmas.h"
#include "board.h"

static uint8_t demo_pista[LEDSTRIP_MAX_LEDS];
static uint32_t demo_pos;

/* Cada fotograma (ev_FOTOGRAMA): pinta dos coches y pide mostrar la pista.
 * Si la tira sigue ocupada con el fotograma anterior, el driver lo aplaza. */
static void demo_fotograma(EVENTO_T ID_evento, uint32_t auxData){
	uint32_t n = drv_ledstrip_longitud();
	(void)ID_evento; (void)auxData;
	for(uint32_t i=0;i<n;i++) demo_pista[i]=0;
	demo_pista[demo_pos]=1;
	demo_pista[(demo_pos+n/2)%n]=2;
	demo_pos=(demo_pos+1)%n;
	drv_ledstrip_mostrar(demo_pista,n);
}

/* Botones 1 y 2: brillo +/- 32. La paleta no cambia: al subir de nuevo se
 * recuperan exactamente los colores configurados. */
static void demo_boton(EVENTO_T ID_evento, uint32_t auxData){
	int32_t b = drv_ledstrip_brillo_obtener();
	(void)ID_evento;
	if(auxData==1) b+=32;
	if(auxData==2) b-=32;
	if(b<0) b=0;
	if(b>255) b=255;
	drv_ledstrip_brillo_establecer((uint8_t)b);
	drv_ledstrip_refrescar();
}

void demo_ledstrip(void){
	rt_FIFO_inicializar();      /* igual que hace bit_counter_strike() al empezar */
	demo_pos=0;
	drv_ledstrip_paleta_establecer(1,255,0,0);     /* coche 1: rojo */
	drv_ledstrip_paleta_establecer(2,0,0,255);     /* coche 2: azul */
	svc_GE_suscribir(ev_FOTOGRAMA,0,demo_fotograma);
	svc_GE_suscribir(ev_PULSAR_BOTON,1,demo_boton);
	svc_alarma_activar(svc_alarma_codificar(true,25,0),ev_FOTOGRAMA,0);   /* ~40 FPS */
	rt_GE_lanzador();
}
