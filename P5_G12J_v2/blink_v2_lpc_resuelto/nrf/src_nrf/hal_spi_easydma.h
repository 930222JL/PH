#ifndef HAL_SPI_EASYDMA_H
#define HAL_SPI_EASYDMA_H

#include <stdbool.h>
#include <stdint.h>

#define HAL_SPI_PIN_UNUSED  (-1)

typedef struct {
    uint8_t instance;
    uint32_t frequency_hz;
    uint8_t mode;
    uint8_t sck_port;
    int8_t sck_pin;
    uint8_t mosi_port;
    int8_t mosi_pin;
    int8_t miso_pin;
    int8_t cs_pin;
} hal_spi_easydma_config_t;

typedef void (*hal_spi_easydma_callback_t)(void);

bool hal_spi_easydma_iniciar(const hal_spi_easydma_config_t *cfg,
                          hal_spi_easydma_callback_t callback);
bool hal_spi_easydma_transmitir(const uint8_t *buffer_ram, uint16_t bytes);
bool hal_spi_easydma_busy(void);

/* El buffer DEBE permanecer en RAM y no modificarse hasta acabar transmision.
 * Ejemplo limitado a SPIM3, modo 0, 4 MHz, TX solamente y sin CS.
 */

#endif /* HAL_SPI_EASYDMA_H */
