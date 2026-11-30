#ifndef RT_EVENTO_T_H
#define RT_EVENTO_T_H

typedef enum{
	ev_VOID =0,
	ev_T_PERIODICO = 1,
	ev_PULSAR_BOTON = 2,
	ev_A_PERIODICA=3,
	ev_BOTON_RETARDO=4,
	ev_BOTON_MUESTREO=5,
	ev_BOTON_REBOTES=6,
	ev_INACTIVIDAD=7,
	ev_LEDSTRIP_FIN=8,   /* P5: termino la transmision de un fotograma a la tira de LEDs */
	ev_FOTOGRAMA=9,      /* P5: tick periodico de refresco visual (p.e. 40 FPS) */
} EVENTO_T;

#define EVENT_TYPES 10

#endif

