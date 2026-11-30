#include "hal_ws2812_spi_codec.h"

void ws2812_spi_generar_tabla(uint8_t tabla[256][5]){
	for(uint32_t v=0; v<256u; v++){
		uint64_t acc = 0;                               /* 8 bits WS * 5 = 40 bits SPI */
		for(int32_t b=7; b>=0; b--){                    /* MSB primero */
			acc = (acc << 5) | (((v >> b) & 1u) ? WS2812_SPI_BIT1 : WS2812_SPI_BIT0);
		}
		tabla[v][0] = (uint8_t)(acc >> 32);
		tabla[v][1] = (uint8_t)(acc >> 24);
		tabla[v][2] = (uint8_t)(acc >> 16);
		tabla[v][3] = (uint8_t)(acc >> 8);
		tabla[v][4] = (uint8_t)(acc);
	}
}

uint32_t ws2812_spi_codificar(uint8_t tabla[256][5], const uint8_t *rgb,
                              uint32_t n_leds, uint8_t *out){
	uint8_t *p = out;
	for(uint32_t i=0; i<n_leds; i++){
		const uint8_t *c[3];
		c[0] = tabla[rgb[3u*i + 1u]];   /* G */
		c[1] = tabla[rgb[3u*i + 0u]];   /* R */
		c[2] = tabla[rgb[3u*i + 2u]];   /* B */
		for(uint32_t k=0; k<3u; k++){
			*p++ = c[k][0]; *p++ = c[k][1]; *p++ = c[k][2]; *p++ = c[k][3]; *p++ = c[k][4];
		}
	}
	return (uint32_t)(p - out);
}
