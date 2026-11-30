/* *****************************************************************************
 * drv_ledstrip.h: driver de la tira de LEDs direccionables (WS2812B).
 *
 * RESPONSABILIDADES (arquitectura app_ / drv_ / hal_)
 *   app_  : el juego. Guarda la pista como un vector de INDICES de color
 *           (uint8_t, 1 por LED), configura la paleta y pide actualizaciones.
 *           No sabe nada de RGB, brillo, GRB ni del metodo de transmision.
 *   drv_  : (este modulo) paleta de 256 entradas, brillo global, conversion
 *           indice -> RGB (framebuffer 3*N bytes), longitud real de la tira
 *           (board.h) y control del envio: un unico fotograma en vuelo,
 *           peticiones simultaneas y notificacion de fin con un evento.
 *   hal_  : hal_ws2812_xxx: protocolo WS2812B y metodo de transmision.
 *
 * PALETA
 *   256 entradas indice -> RGB. Indice 0 = negro y 255 = blanco, RESERVADOS
 *   (no se pueden cambiar); 1..254 configurables. El brillo global escala el
 *   RGB al construir el fotograma (RGB * brillo / 255) sin modificar los colores
 *   configurados: al subir el brillo de nuevo se recuperan exactamente.
 *
 * CONCURRENCIA
 *   Las funciones publicas se llaman SOLO desde modo thread. El unico codigo que
 *   puede ejecutarse en IRQ es el callback de fin que pasa el HAL (interno).
 *   Mientras hay un fotograma en transmision, una nueva peticion no se pierde ni
 *   bloquea: se anota (solo la ultima, que sustituye a las anteriores) y se envia
 *   al terminar el actual, con el contenido mas reciente.
 *
 * EVENTOS
 *   Al terminar cada transmision se encola ev_LEDSTRIP_FIN (via el callback que
 *   se pasa en iniciar). El driver se suscribe a el para lanzar el envio
 *   pendiente; la aplicacion puede suscribirse tambien (prioridad > 0 para
 *   ejecutarse despues del driver).
 * ****************************************************************************/
#ifndef DRV_LEDSTRIP_H
#define DRV_LEDSTRIP_H

#include <stdint.h>
#include <stdbool.h>
#include "rt_evento_t.h"

#define DRV_LEDSTRIP_INDICE_NEGRO   0u
#define DRV_LEDSTRIP_INDICE_BLANCO  255u
#define DRV_LEDSTRIP_PALETA_TAM     256u

/* Resultado de pedir un fotograma */
typedef enum {
	DRV_LEDSTRIP_ENVIADO,    /* transmision iniciada ahora */
	DRV_LEDSTRIP_APLAZADO,   /* hay una en curso: se enviara al terminar (con los datos mas recientes) */
	DRV_LEDSTRIP_ERROR       /* el HAL rechazo el envio */
} drv_ledstrip_res_t;

/* Inicia el driver y el HAL. cb_encolar: funcion para encolar eventos (rt_FIFO_encolar).
 * Debe llamarse despues de rt_FIFO_inicializar y de rt_GE_iniciar. */
bool drv_ledstrip_iniciar(void (*cb_encolar)(EVENTO_T ID_evento, uint32_t auxData));

/* Numero real de LEDs de la tira (el de board.h). La app debe adaptarse a este valor. */
uint32_t drv_ledstrip_longitud(void);

/* Configura el color de un indice. Devuelve false (sin cambios) para los indices
 * reservados 0 (negro) y 255 (blanco). No actualiza la tira: se aplica en el
 * siguiente fotograma. */
bool drv_ledstrip_paleta_establecer(uint8_t indice, uint8_t r, uint8_t g, uint8_t b);

/* Lee el color configurado (sin brillo aplicado) de un indice */
void drv_ledstrip_paleta_obtener(uint8_t indice, uint8_t *r, uint8_t *g, uint8_t *b);

/* Brillo global 0..255. Se aplica en el siguiente fotograma; llamar a
 * drv_ledstrip_refrescar() para verlo ya sobre la pista dibujada. */
void drv_ledstrip_brillo_establecer(uint8_t brillo);
uint8_t drv_ledstrip_brillo_obtener(void);

/* Muestra la pista: indices[0..n-1], un indice de paleta por LED. El driver COPIA
 * el vector (la app puede modificarlo al volver). Si n < longitud el resto se
 * apaga; si n > longitud se ignora el exceso. n == 0 apaga la tira. */
drv_ledstrip_res_t drv_ledstrip_mostrar(const uint8_t *indices, uint32_t n);

/* Vuelve a mostrar la ultima pista (p.e. tras cambiar paleta o brillo) */
drv_ledstrip_res_t drv_ledstrip_refrescar(void);

/* true si hay un fotograma en transmision */
bool drv_ledstrip_ocupado(void);

/* Manejador de ev_LEDSTRIP_FIN (el driver lo suscribe solo; publico para pruebas) */
void drv_ledstrip_actualizar(EVENTO_T ID_evento, uint32_t auxData);

/* Estadisticas de depuracion: fotogramas enviados y peticiones aplazadas */
void drv_ledstrip_estadisticas(uint32_t *enviados, uint32_t *aplazados);

#endif /* DRV_LEDSTRIP_H */
