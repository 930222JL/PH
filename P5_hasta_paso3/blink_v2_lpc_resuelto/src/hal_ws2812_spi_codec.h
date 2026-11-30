/* *****************************************************************************
 * hal_ws2812_spi_codec.h: codificacion de un fotograma WS2812B para transmitirlo
 * por SPI. Codigo SIN hardware (se puede probar en cualquier plataforma).
 *
 * SPI a 4 Mbit/s: cada bit SPI dura 250 ns, cada bit WS2812 ocupa 5 bits SPI
 * (1,25 us):   WS 0 -> 1 0 0 0 0  (alto 250 ns)
 *              WS 1 -> 1 1 1 0 0  (alto 750 ns)
 * Un byte de color (8 bits WS) = 40 bits SPI = 5 bytes; un LED = 15 bytes.
 * ****************************************************************************/
#ifndef HAL_WS2812_SPI_CODEC_H
#define HAL_WS2812_SPI_CODEC_H
#include <stdint.h>

#define WS2812_SPI_BYTES_POR_LED 15u
#define WS2812_SPI_BIT0          0x10u   /* 1 0 0 0 0 */
#define WS2812_SPI_BIT1          0x1Cu   /* 1 1 1 0 0 */

/* Bytes necesarios para el tiempo de reset (a 4 Mbit/s = 4 bits por us) */
#define WS2812_SPI_BYTES_RESET(us) (((us) * 4u + 7u) / 8u)

/* Genera la tabla de 256 entradas x 5 bytes (byte de color -> 5 bytes SPI) */
void ws2812_spi_generar_tabla(uint8_t tabla[256][5]);

/* Codifica n LEDs (rgb = R,G,B por LED) en out (15*n bytes) usando la tabla.
 * Devuelve el numero de bytes escritos. Reordena a GRB. */
uint32_t ws2812_spi_codificar(uint8_t tabla[256][5], const uint8_t *rgb,
                              uint32_t n_leds, uint8_t *out);
#endif
