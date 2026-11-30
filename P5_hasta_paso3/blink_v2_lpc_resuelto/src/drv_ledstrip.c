/* *****************************************************************************
 * drv_ledstrip.c: ver drv_ledstrip.h
 * ****************************************************************************/
#include "drv_ledstrip.h"
#include "hal_ws2812.h"
#include "svc_critica.h"
#include "svc_GE.h"
#include "board.h"

#define N_LEDS  LEDSTRIP_NUM_LEDS

/* ---- Memoria (RAM): 768 + 768 + N + 3N bytes; para N = 162: 2,2 KB ---- */
static uint8_t s_paleta[DRV_LEDSTRIP_PALETA_TAM][3];   /* colores configurados (RGB) */
static uint8_t s_lut[DRV_LEDSTRIP_PALETA_TAM][3];      /* paleta con brillo ya aplicado */
static bool    s_lut_valida;                           /* false: hay que reconstruir s_lut */
static uint8_t s_brillo;
static uint8_t s_indices[N_LEDS];                      /* ultima pista (copia propia) */
static uint8_t s_frame[3u * N_LEDS];                   /* fotograma RGB que se entrega al HAL */

/* Control del envio. s_tx_activa y s_pendiente se comparten con el callback del
 * HAL, que puede ejecutarse en IRQ: se tocan en seccion critica desde thread. */
static volatile bool s_tx_activa;
static volatile bool s_pendiente;
static void (*s_cb_encolar)(EVENTO_T, uint32_t);
static uint32_t s_enviados, s_aplazados;

/* Paleta por defecto: negro, 7 colores basicos y blanco; el resto, negro.
 * La app configura los que necesite al iniciar. */
static const uint8_t k_defecto[8][3] = {
	{0,0,0}, {255,0,0}, {0,255,0}, {0,0,255}, {255,160,0}, {255,0,255}, {0,255,255}, {128,0,255}
};

/* Reconstruye la paleta con el brillo aplicado: c * brillo / 255, redondeando.
 * Con brillo 255 es la identidad; las entradas 0 (negro) quedan siempre a 0. */
static void reconstruir_lut(void){
	for(uint32_t i=0; i<DRV_LEDSTRIP_PALETA_TAM; i++){
		for(uint32_t c=0; c<3u; c++){
			s_lut[i][c] = (uint8_t)(((uint32_t)s_paleta[i][c] * s_brillo + 127u) / 255u);
		}
	}
	s_lut_valida = true;
}

/* Convierte la pista (indices) en el fotograma RGB */
static void renderizar(void){
	if(!s_lut_valida) reconstruir_lut();
	for(uint32_t i=0; i<N_LEDS; i++){
		const uint8_t *c = s_lut[s_indices[i]];     /* uint8_t: siempre dentro de 0..255 */
		s_frame[3u*i + 0u] = c[0];
		s_frame[3u*i + 1u] = c[1];
		s_frame[3u*i + 2u] = c[2];
	}
}

/* Callback de fin del HAL (IRQ o thread segun la implementacion): corto y sin bloqueos.
 * Libera la tira y avisa al runtime; el trabajo pesado se hace en thread. */
static void fin_transmision(void){
	s_tx_activa = false;
	if(s_cb_encolar) s_cb_encolar(ev_LEDSTRIP_FIN, 0);
}

/* Intenta transmitir ahora; si hay un fotograma en vuelo anota la peticion */
static drv_ledstrip_res_t lanzar(void){
	svc_critica_t sc = svc_critica_entrar();       /* test-and-set atomico frente al callback */
	if(s_tx_activa){
		s_pendiente = true;
		s_aplazados++;
		svc_critica_salir(sc);
		return DRV_LEDSTRIP_APLAZADO;
	}
	s_tx_activa = true;
	svc_critica_salir(sc);

	renderizar();                                   /* fuera de la seccion critica: la tira esta reservada */
	if(!hal_ws2812_enviar(s_frame, N_LEDS)){
		s_tx_activa = false;                        /* no deberia pasar: HAL y driver desincronizados */
		return DRV_LEDSTRIP_ERROR;
	}
	s_enviados++;
	return DRV_LEDSTRIP_ENVIADO;
}

bool drv_ledstrip_iniciar(void (*cb_encolar)(EVENTO_T ID_evento, uint32_t auxData)){
	s_cb_encolar = cb_encolar;
	for(uint32_t i=0; i<DRV_LEDSTRIP_PALETA_TAM; i++){
		for(uint32_t c=0; c<3u; c++) s_paleta[i][c] = (i<8u) ? k_defecto[i][c] : 0u;
	}
	s_paleta[DRV_LEDSTRIP_INDICE_BLANCO][0] = 255u;
	s_paleta[DRV_LEDSTRIP_INDICE_BLANCO][1] = 255u;
	s_paleta[DRV_LEDSTRIP_INDICE_BLANCO][2] = 255u;
	s_brillo = LEDSTRIP_BRILLO_INICIAL;
	s_lut_valida = false;
	for(uint32_t i=0; i<N_LEDS; i++) s_indices[i] = 0;
	s_tx_activa = false;
	s_pendiente = false;
	s_enviados = s_aplazados = 0;

	svc_GE_suscribir(ev_LEDSTRIP_FIN, 0, drv_ledstrip_actualizar);
	return hal_ws2812_iniciar(fin_transmision);
}

uint32_t drv_ledstrip_longitud(void){ return N_LEDS; }

bool drv_ledstrip_paleta_establecer(uint8_t indice, uint8_t r, uint8_t g, uint8_t b){
	if(indice == DRV_LEDSTRIP_INDICE_NEGRO || indice == DRV_LEDSTRIP_INDICE_BLANCO) return false;
	s_paleta[indice][0] = r;
	s_paleta[indice][1] = g;
	s_paleta[indice][2] = b;
	s_lut_valida = false;                      /* se reconstruye en el siguiente fotograma */
	return true;
}

void drv_ledstrip_paleta_obtener(uint8_t indice, uint8_t *r, uint8_t *g, uint8_t *b){
	if(r) *r = s_paleta[indice][0];
	if(g) *g = s_paleta[indice][1];
	if(b) *b = s_paleta[indice][2];
}

void drv_ledstrip_brillo_establecer(uint8_t brillo){
	if(brillo != s_brillo){
		s_brillo = brillo;
		s_lut_valida = false;
	}
}

uint8_t drv_ledstrip_brillo_obtener(void){ return s_brillo; }

drv_ledstrip_res_t drv_ledstrip_mostrar(const uint8_t *indices, uint32_t n){
	if(indices == 0) n = 0;
	if(n > N_LEDS) n = N_LEDS;
	for(uint32_t i=0; i<n; i++) s_indices[i] = indices[i];
	for(uint32_t i=n; i<N_LEDS; i++) s_indices[i] = DRV_LEDSTRIP_INDICE_NEGRO;
	return lanzar();
}

drv_ledstrip_res_t drv_ledstrip_refrescar(void){ return lanzar(); }

bool drv_ledstrip_ocupado(void){ return s_tx_activa; }

/* Thread: al terminar un fotograma, si se pidio otro mientras tanto, se envia ahora.
 * Invariante: si s_pendiente es true, habra un ev_LEDSTRIP_FIN posterior que lo atienda. */
void drv_ledstrip_actualizar(EVENTO_T ID_evento, uint32_t auxData){
	(void)auxData;
	if(ID_evento != ev_LEDSTRIP_FIN) return;
	svc_critica_t sc = svc_critica_entrar();
	bool pendiente = s_pendiente;
	s_pendiente = false;
	svc_critica_salir(sc);
	if(pendiente) (void)lanzar();
}

void drv_ledstrip_estadisticas(uint32_t *enviados, uint32_t *aplazados){
	if(enviados) *enviados = s_enviados;
	if(aplazados) *aplazados = s_aplazados;
}
