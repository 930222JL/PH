#ifdef GPIO
#include "hal_ws2812.h"
#include "hal_irq.h"
#include <nrf.h>

#define MAX_LEDS 162
#define BYTES_LED 3
#define BYTES_DATOS (MAX_LEDS*BYTES_LED)


/* Version deliberadamente minima. */
static uint32_t s_mask = 0u;
static bool s_initialized = false;

#define SEND_ONE  do {                   \
    NRF_P0->OUTSET = s_mask;             \
    __ASM volatile (                     \
        "nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\t" \
        "nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\t" \
        "nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\t" \
        "nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\t" \
        "nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\t" \
        "nop\n\t" \
    );                                   \
    NRF_P0->OUTCLR = s_mask;             \
    __ASM volatile (                     \
        "nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\t" \
        "nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\t" \
        "nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\t" \
    );                                   \
} while (0)

#define SEND_ZERO do {                   \
    NRF_P0->OUTSET = s_mask;             \
    __ASM volatile (                     \
        "nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\t" \
        "nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\t" \
    );                                   \
    NRF_P0->OUTCLR = s_mask;             \
    __ASM volatile (                     \
        "nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\t" \
        "nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\t" \
        "nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\t" \
        "nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\t" \
        "nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\t" \
    );                                   \
} while (0)

static void send_byte(uint8_t v)
{
    if (v & 0x80u) { SEND_ONE; } else { SEND_ZERO; }
    if (v & 0x40u) { SEND_ONE; } else { SEND_ZERO; }
    if (v & 0x20u) { SEND_ONE; } else { SEND_ZERO; }
    if (v & 0x10u) { SEND_ONE; } else { SEND_ZERO; }
    if (v & 0x08u) { SEND_ONE; } else { SEND_ZERO; }
    if (v & 0x04u) { SEND_ONE; } else { SEND_ZERO; }
    if (v & 0x02u) { SEND_ONE; } else { SEND_ZERO; }
    if (v & 0x01u) { SEND_ONE; } else { SEND_ZERO; }
}

/* Muy aproximado: solo busca mantener DIN bajo durante el reset/latch. */
static void pausa_latch_demo(void)
{
    volatile uint32_t i;
    for (i = 0u; i < 20000u; ++i) {
        __ASM volatile ("nop");
    }
}

bool hal_ws2812_iniciar(const hal_ws2812_config_t *cfg)
{
    if (cfg == 0 || cfg->led_type != HAL_LED_TYPE_WS2812B ||
        cfg->count> MAX_LEDS || cfg->data_port != 0u ||
        cfg->data_pin < 0 || cfg->data_pin > 15)
        return false;

    s_mask = 1UL << (uint8_t)cfg->data_pin;
    NRF_P0->OUTCLR = s_mask;
    NRF_P0->PIN_CNF[(uint8_t)cfg->data_pin] =
        (GPIO_PIN_CNF_DIR_Output       << GPIO_PIN_CNF_DIR_Pos) |
        (GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos) |
        (GPIO_PIN_CNF_PULL_Disabled    << GPIO_PIN_CNF_PULL_Pos) |
        (GPIO_PIN_CNF_DRIVE_H0H1       << GPIO_PIN_CNF_DRIVE_Pos) |
        (GPIO_PIN_CNF_SENSE_Disabled   << GPIO_PIN_CNF_SENSE_Pos);
    s_initialized = true;
    return true;
}

bool hal_ws2812_mostrar(const uint8_t *datos,uint16_t size)
{
    uint16_t i;
    if (!s_initialized) return false;
		uint32_t estado=hal_irq_estado();
		hal_irq_desactivar();
    for (i = 0u; i <size ; i+=3) {
        send_byte(datos[i+1]);
        send_byte(datos[i]);
        send_byte(datos[i+2]);
    }
    NRF_P0->OUTCLR = s_mask;
    pausa_latch_demo();
		hal_irq_activar(estado);
    return true;
}

bool hal_ws2812_ocupado(void)
{
    return false; /* GPIO es SINCRONO en este ejemplo */
}
#endif