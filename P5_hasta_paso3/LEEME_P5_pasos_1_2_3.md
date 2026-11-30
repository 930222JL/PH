# P5 · Pasos 1, 2 y 3 — versión mínima sobre tu proyecto

`blink_v2_lpc_resuelto/` es **tu proyecto original (P5.zip)** con solo lo necesario añadido.
Los ficheros que no aparecen en las listas de abajo son **idénticos byte a byte** al original
(se han quitado las carpetas `Objects`, como en un *clean*).

## Ficheros NUEVOS (14 + 2 opcionales)

| Fichero | Para qué |
|---|---|
| `src/svc_critica.c/.h` | **Paso 1.** Sección crítica: `entrar()` guarda el estado de las IRQ y las desactiva; `salir(estado)` **restaura el que había** (no las activa a ciegas). Se apoya en `hal_irq`, sin código de plataforma. |
| `src/hal_ws2812.h` | **Paso 2.** Interfaz común del HAL de la tira (`iniciar`, `enviar`, `ocupado`) y contrato del callback de fin. |
| `nrf/src_nrf/hal_ws2812_spi_nrf.c` | nRF: SPIM2 + EasyDMA, asíncrono (4 Mbit/s, 5 bits SPI por bit WS2812, reset 300 µs). |
| `nrf/src_nrf/hal_ws2812_gpio_nrf.c` | nRF: bit-banging temporizado con el contador DWT (no depende de -O0/-O3). |
| `lpc/src_lpc/hal_ws2812_gpio_lpc.c` | LPC2105 (simulador): bit-banging con bucles de cuenta, solo para ver el protocolo. |
| `src/hal_ws2812_spi_codec.c/.h` | Codificación SPI de la trama (sin hardware, probada en PC). |
| `src/hal_ws2812_mock.c/.h` | HAL simulado para pruebas automáticas (`LEDSTRIP_TX=3`). |
| `src/drv_ledstrip.c/.h` | **Paso 3.** Paleta de 256 colores (0 = negro y 255 = blanco reservados), brillo global que no altera la paleta, longitud de tira desde `board.h` (hasta 162) y control del envío (un fotograma en vuelo; si llega otro se aplaza y se envía el más reciente). |
| `src/drv_ledstrip_test.c/.h` | Pruebas automáticas del driver. |
| `src/demo_ledstrip.c/.h` | *(opcional)* demo: dos coches recorren la pista a 40 FPS, botones 1/2 = brillo ±. Se puede borrar. |

## Ficheros EXISTENTES modificados (solo añaden, salvo `rt_fifo.c`)

| Fichero | Cambio |
|---|---|
| `src/rt_evento_t.h` | +2 eventos (`ev_LEDSTRIP_FIN`, `ev_FOTOGRAMA`) y `EVENT_TYPES` 8→10. |
| `src/rt_fifo.c` | `hal_irq_*` → `svc_critica_*` y el **timestamp se toma antes de entrar** en la sección crítica (la división de 64 bits ya no bloquea las IRQ). Nada más. |
| `src/drv_watchdog.c` | `iniciar` y `alimentar` dentro de sección crítica (guion, Paso 1). |
| `src/main.c` | 3 `#include`, la línea `drv_ledstrip_iniciar(rt_FIFO_encolar);` y 2 líneas **comentadas** (demo y pruebas). |
| `src/board.h`, `board_lpc.h`, `reserva_gpio_lpc2105.h`, `board_nrf52840dk.h`, `board_nrf52840_dongle.h` | Solo macros `LEDSTRIP_*` (pines, nº de LEDs, método de envío, reset, brillo inicial). |
| `nrf/keil/blink_nrf.uvprojx`, `lpc/keil/blink_lpc.uvproj` | Solo añaden los ficheros nuevos a los grupos. |

El detalle línea a línea está en `cambios_ficheros_existentes.patch`. Si tu copia local de algún fichero
difiere de P5.zip, aplica a mano esas pocas líneas en lugar de sobrescribir.

## NO se ha tocado (a propósito)

`rt_GE.c`, `hal_wdt_lpc.c`, `rt_fifo.h`, `rt_fifo_test.*`, `hal_ext_int_*`, `drv_botones.c`, `hal_irq_*`, `hal_tiempo_*`…
Todo lo que ya te funcionaba sigue igual.

## Cómo usarlo

1. **Pines (nRF52840 DK):** DIN → **P0.04** (A1), 5 V y GND. **P0.03** lo usa el SPIM como SCK: déjalo **sin conectar**.
2. **Nº de LEDs:** por defecto 5. Para 81 o 162: *Options → C/C++ → Define* → `LEDSTRIP_NUM_LEDS=162`.
3. **Método de envío:** por defecto SPI+DMA en nRF y GPIO en LPC. Para bit-banging en nRF: `LEDSTRIP_TX=1`.
4. **Ver la tira:** en `main.c`, comenta `bit_counter_strike();` y descomenta `//demo_ledstrip();`
   (ambas entran en el lanzador y no vuelven). Ojo: sigue activo el timeout de inactividad de ~15 s de la P4,
   así que pulsa un botón de vez en cuando o la placa se duerme.
5. **Pruebas automáticas:** define `LEDSTRIP_TX=3`, comenta `bit_counter_strike();` y descomenta
   `//drv_ledstrip_probar();`. Devuelve 1 si todo es correcto (si falla, `drv_ledstrip_test_fallo` guarda la línea).
6. El brillo inicial es **32**: 162 LEDs en blanco pleno pueden pedir ~10 A. Súbelo con cuidado.

## Qué se ha comprobado y qué NO

Comprobado **en el PC** (compilador de PC, hardware simulado): pruebas del driver con 5, 81 y 162 LEDs;
cola de eventos y secciones críticas anidadas (estado de IRQ restaurado); codificación SPI decodificada
bit a bit con 200 tiras aleatorias; lógica del HAL SPI con registros falsos (reset de 150 bytes = 300 µs,
rechazo si está ocupado, liberación en la IRQ de fin); sintaxis de todos los ficheros nuevos y de `main.c`
para nRF y LPC.

**No comprobado:** compilación con Keil/armcc ni ejecución en la placa. Faltan por medir con osciloscopio
los pulsos del modo GPIO, y por probar que la tira acepta los 3,3 V de la salida del nRF
(la entrada DIN pide ≥ 0,7·VDD = 3,5 V con 5 V; si falla, alimentar la tira a ~4,5 V o usar adaptador de nivel).

## Fallos tuyos que he dejado sin tocar (opcionales, por si los quieres arreglar)

- `hal_wdt_lpc.c`: la condición `if(!irq_estaban_deshabilitadas)` compara el CPSR entero, así que **no reactiva
  las IRQ**. Con el cambio de `drv_watchdog.c` queda compensado (el estado se restaura al salir), pero el HAL
  sigue teniendo el fallo.
- `rt_GE.c`: `svc_GE_suscribir` compara con `[i]` en vez de `[i-1]` (la prioridad no ordena nada) y
  `svc_GE_cancelar` lee `[n+1]` fuera del array con la lista llena.
- `main.c`: `rt_FIFO_inicializar()` se llama dentro de `bit_counter_strike()`, después de arrancar alarmas y botones.
- `rt_fifo_test.c` usa `RT_FIFO_TAM`, que solo está definido en `rt_fifo.c`.

## Para la memoria (resumen de decisiones)

- **Paso 1:** ventana crítica de `encolar` = comprobar hueco + copiar 3 campos + actualizar índices/contadores;
  timestamp fuera. `svc_critica` restaura el estado previo, por lo que es anidable y válida desde thread y handler.
  Limitación asumida: el timestamp de dos eventos casi simultáneos puede quedar desordenado unos µs.
- **Paso 2:** una interfaz, varias implementaciones elegidas en `board.h`. SPI+DMA libera la CPU; el bit-banging
  usa DWT en vez de contar instrucciones y solo bloquea IRQ durante los 24 bits de un LED (~30 µs).
  El HAL copia/codifica el buffer antes de volver, así que el driver puede reutilizar su fotograma de inmediato.
- **Paso 3:** la paleta se guarda tal cual y el brillo se aplica al construir el fotograma
  (`c·brillo/255` redondeado), por eso al volver a 255 se recuperan los colores originales exactos.
