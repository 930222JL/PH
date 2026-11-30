/* *****************************************************************************
 * drv_ledstrip_test.c: pruebas automaticas del driver de la tira con el HAL
 * simulado (hal_ws2812_mock). Se ejecutan en el target Test (LEDSTRIP_TX=3).
 *
 * El mock no termina solo: cada prueba llama a hal_ws2812_mock_completar() para
 * emular la IRQ de fin de transmision y a drv_ledstrip_actualizar() para emular
 * el despacho del evento ev_LEDSTRIP_FIN por el gestor de eventos.
 * ****************************************************************************/
#include "board.h"

#if LEDSTRIP_TX == LEDSTRIP_TX_MOCK

#include "drv_ledstrip_test.h"
#include "drv_ledstrip.h"
#include "hal_ws2812_mock.h"
#include "rt_GE.h"

volatile uint32_t drv_ledstrip_test_fallo = 0;
#define CHECK(c) do{ if(!(c)){ drv_ledstrip_test_fallo = __LINE__; return 0; } }while(0)

static uint32_t s_n_fin;                 /* eventos de fin recibidos */
static EVENTO_T s_ultimo_ev;

/* Sustituye a rt_FIFO_encolar: solo anota el evento */
static void encolar_falso(EVENTO_T id, uint32_t aux){
	(void)aux; s_ultimo_ev = id; s_n_fin++;
}

/* Termina la transmision en curso y despacha el evento al driver, como el runtime */
static void terminar_y_despachar(void){
	uint32_t antes = s_n_fin;
	hal_ws2812_mock_completar();
	if(s_n_fin != antes) drv_ledstrip_actualizar(s_ultimo_ev, 0);
}

static uint8_t escalar(uint8_t c, uint8_t b){ return (uint8_t)(((uint32_t)c * b + 127u) / 255u); }

/* Comprueba que el ultimo fotograma enviado al HAL es el esperado */
static uint32_t frame_es(uint8_t brillo, uint8_t pr, uint8_t pg, uint8_t pb){
	uint32_t n; const uint8_t *f = hal_ws2812_mock_ultimo(&n);
	CHECK(n == LEDSTRIP_NUM_LEDS);
	/* LED 0 -> indice 1 con color (pr,pg,pb); LED 1 -> negro; LED 2 -> blanco; resto negro */
	CHECK(f[0] == escalar(pr,brillo) && f[1] == escalar(pg,brillo) && f[2] == escalar(pb,brillo));
	CHECK(f[3] == 0 && f[4] == 0 && f[5] == 0);
	CHECK(f[6] == escalar(255,brillo) && f[7] == escalar(255,brillo) && f[8] == escalar(255,brillo));
	for(uint32_t k=9; k<3u*n; k++) CHECK(f[k] == 0);
	return 1;
}

uint32_t drv_ledstrip_probar(void){
	uint8_t r, g, b;
	uint8_t pista[LEDSTRIP_MAX_LEDS + 4];
	drv_ledstrip_test_fallo = 0;
	s_n_fin = 0;

	rt_GE_iniciar();                                   /* tabla de suscripciones limpia */
	CHECK(drv_ledstrip_iniciar(encolar_falso));
	CHECK(drv_ledstrip_longitud() == LEDSTRIP_NUM_LEDS);
	CHECK(drv_ledstrip_brillo_obtener() == LEDSTRIP_BRILLO_INICIAL);

	/* --- Paleta: indices reservados y configuracion --- */
	CHECK(!drv_ledstrip_paleta_establecer(0, 9, 9, 9));
	CHECK(!drv_ledstrip_paleta_establecer(255, 9, 9, 9));
	drv_ledstrip_paleta_obtener(0, &r, &g, &b);   CHECK(r == 0 && g == 0 && b == 0);
	drv_ledstrip_paleta_obtener(255, &r, &g, &b); CHECK(r == 255 && g == 255 && b == 255);
	CHECK(drv_ledstrip_paleta_establecer(1, 200, 100, 50));
	drv_ledstrip_paleta_obtener(1, &r, &g, &b);   CHECK(r == 200 && g == 100 && b == 50);

	/* --- Fotograma con brillo maximo: colores exactos --- */
	pista[0] = 1; pista[1] = 0; pista[2] = 255;
	drv_ledstrip_brillo_establecer(255);
	CHECK(drv_ledstrip_mostrar(pista, 3) == DRV_LEDSTRIP_ENVIADO);
	CHECK(drv_ledstrip_ocupado());
	CHECK(frame_es(255, 200,100,50));
	terminar_y_despachar();
	CHECK(!drv_ledstrip_ocupado());
	CHECK(s_n_fin == 1 && s_ultimo_ev == ev_LEDSTRIP_FIN);

	/* --- Brillo medio: escala sin tocar la paleta; n < longitud apaga el resto --- */
	drv_ledstrip_brillo_establecer(128);
	drv_ledstrip_paleta_obtener(1, &r, &g, &b);   CHECK(r == 200 && g == 100 && b == 50);
	CHECK(drv_ledstrip_refrescar() == DRV_LEDSTRIP_ENVIADO);     /* misma pista, nuevo brillo */
	CHECK(frame_es(128, 200,100,50));
	terminar_y_despachar();

	/* --- Brillo 0: todo negro, incluido el blanco --- */
	drv_ledstrip_brillo_establecer(0);
	CHECK(drv_ledstrip_refrescar() == DRV_LEDSTRIP_ENVIADO);
	CHECK(frame_es(0, 200,100,50));
	terminar_y_despachar();

	/* --- Volver a 255 recupera exactamente los colores configurados --- */
	drv_ledstrip_brillo_establecer(255);
	CHECK(drv_ledstrip_refrescar() == DRV_LEDSTRIP_ENVIADO);
	CHECK(frame_es(255, 200,100,50));
	terminar_y_despachar();

	/* --- Cambiar un color de la paleta y refrescar: la pista ya dibujada cambia --- */
	CHECK(drv_ledstrip_paleta_establecer(1, 10, 20, 30));
	CHECK(drv_ledstrip_refrescar() == DRV_LEDSTRIP_ENVIADO);
	CHECK(frame_es(255, 10,20,30));
	terminar_y_despachar();

	/* --- Peticiones simultaneas: con un fotograma en vuelo no se pierde ni bloquea;
	 *     se envia solo el mas reciente al terminar --- */
	{
		uint32_t env0 = hal_ws2812_mock_envios(), ap0, e_;
		drv_ledstrip_estadisticas(&e_, &ap0);
		pista[0] = 0; pista[1] = 0; pista[2] = 255;
		CHECK(drv_ledstrip_mostrar(pista, 3) == DRV_LEDSTRIP_ENVIADO);      /* A: sale */
		pista[0] = 1; pista[1] = 1; pista[2] = 1;
		CHECK(drv_ledstrip_mostrar(pista, 3) == DRV_LEDSTRIP_APLAZADO);     /* B: espera */
		pista[0] = 1; pista[1] = 0; pista[2] = 255;
		CHECK(drv_ledstrip_mostrar(pista, 3) == DRV_LEDSTRIP_APLAZADO);     /* C: sustituye a B */
		CHECK(hal_ws2812_mock_envios() == env0 + 1);                        /* solo A ha salido */
		terminar_y_despachar();                                             /* fin de A -> sale C */
		CHECK(hal_ws2812_mock_envios() == env0 + 2);
		CHECK(drv_ledstrip_ocupado());
		CHECK(frame_es(255, 10,20,30));                            /* contenido de C */
		terminar_y_despachar();                                             /* fin de C: nada pendiente */
		CHECK(hal_ws2812_mock_envios() == env0 + 2);
		CHECK(!drv_ledstrip_ocupado());
		{ uint32_t ap1; drv_ledstrip_estadisticas(&e_, &ap1); CHECK(ap1 == ap0 + 2); }
		CHECK(hal_ws2812_mock_rechazos() == 0);                             /* el driver nunca fuerza al HAL */
	}

	/* --- Longitudes: n mayor que la tira se recorta; NULL/0 apaga --- */
	for(uint32_t i=0; i<sizeof(pista); i++) pista[i] = 1;
	CHECK(drv_ledstrip_mostrar(pista, sizeof(pista)) == DRV_LEDSTRIP_ENVIADO);
	{ uint32_t n; const uint8_t *f = hal_ws2812_mock_ultimo(&n); CHECK(n == LEDSTRIP_NUM_LEDS); CHECK(f[3u*(n-1u)] == 10); }
	terminar_y_despachar();
	CHECK(drv_ledstrip_mostrar(0, 0) == DRV_LEDSTRIP_ENVIADO);
	{ uint32_t n; const uint8_t *f = hal_ws2812_mock_ultimo(&n); for(uint32_t k=0;k<3u*n;k++) CHECK(f[k] == 0); }
	terminar_y_despachar();

	return 1;
}

#else
typedef int ledstrip_test_unidad_vacia_t;   /* evita una unidad de traduccion vacia */
#endif /* LEDSTRIP_TX_MOCK */
