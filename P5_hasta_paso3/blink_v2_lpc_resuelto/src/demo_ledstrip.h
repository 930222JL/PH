#ifndef DEMO_LEDSTRIP_H
#define DEMO_LEDSTRIP_H

/* Demo opcional de los pasos 2 y 3: dos "coches" (indices 1 y 2 de la paleta)
 * recorren la pista a 40 FPS, con refresco dirigido por eventos. Botones 1 y 2:
 * brillo +/-. NO retorna (entra en el lanzador). Se llama desde main en lugar de
 * bit_counter_strike() (que tambien entra en el lanzador y no retorna); main ya
 * ha ejecutado rt_GE_iniciar, svc_alarma_iniciar, drv_botones_iniciar y
 * drv_ledstrip_iniciar. Aviso: sigue vigente el timeout de inactividad del
 * runtime (se duerme si no hay pulsaciones durante ~15 s): pulsa un boton de vez
 * en cuando. */
void demo_ledstrip(void);

#endif
