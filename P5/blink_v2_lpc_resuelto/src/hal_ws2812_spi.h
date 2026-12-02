
#ifndef HAL_WS2812_SPI_H
#define HAL_WS2812_SPI_H

#include <stdbool.h>
#include <stdint.h>

/* Solo el caso de prueba de cinco WS2812B. */
#define HAL_LED_TYPE_WS2812B  1u

typedef struct {
    uint8_t led_type;
    uint16_t count;
    uint8_t data_port;
    int8_t data_pin;
    /* Campos necesarios solo cuando se compila el backend SPI. */
    uint8_t spi_instance;
    uint32_t spi_freq_hz;
    uint8_t spi_mode;
    uint8_t spi_sck_port;
    int8_t spi_sck_pin;
    int8_t spi_miso_pin;
    int8_t spi_cs_pin;
} hal_ws2812_config_t;

/* Cada proyecto compila exactamente UNA implementacion:
 * hal_ws2812_spi.c / hal_ws2812_gpio_nrf.c / hal_ws2812_gpio_lpc.c
 */
bool hal_ws2812_spi_iniciar(const hal_ws2812_config_t *cfg);
bool hal_ws2812_spi_mostrar(const uint8_t *datos,uint16_t size);
bool hal_ws2812_spi_ocupado(void);

#endif /* HAL_WS2812_DEMO_H */
