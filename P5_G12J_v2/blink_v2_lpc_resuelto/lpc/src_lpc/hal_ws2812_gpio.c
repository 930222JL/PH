#include "hal_ws2812.h"
#include "hal_irq.h"
#include <LPC210x.H>

#define MAX_LEDS 162
#define BYTES_LED 3
#define BYTES_DATOS (MAX_LEDS*BYTES_LED)

static uint32_t s_mask = 0u;
static bool s_initialized = false;

/* Retardos falsos para SIMULACION, deliberadamente sin calibrar. */
static void demora(uint32_t n)
{
    volatile uint32_t i;
    for (i = 0u; i < n; ++i) { /* bucle visible al simulador */ }
}

static void send_bit(uint8_t v)
{
    IOSET = s_mask;
    demora(v ? 40u : 12u);
    IOCLR = s_mask;
    demora(v ? 16u : 44u);
}

static void send_byte(uint8_t v)
{
    uint8_t bit;
    for (bit = 0u; bit < 8u; ++bit) {
        send_bit((uint8_t)((v >> (7u - bit)) & 1u));
    }
}

bool hal_ws2812_iniciar(const hal_ws2812_config_t *cfg)
{
    uint32_t pos;
    if (cfg == 0 || cfg->led_type != HAL_LED_TYPE_WS2812B ||
        cfg->count> MAX_LEDS || cfg->data_port != 0u ||
        cfg->data_pin < 0 || cfg->data_pin > 15)
        return false;
    pos = (uint32_t)(uint8_t)cfg->data_pin;
    s_mask = 1u << pos;
    PINSEL0 &= ~(3u << (pos * 2u));
    IOCLR = s_mask;
    IODIR |= s_mask;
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
    IOCLR = s_mask;
    demora(1000u);
		hal_irq_activar(estado);
    return true;
}

bool hal_ws2812_ocupado(void)
{
    return false; /* GPIO bloqueante (sincrono); tiempo en Keil no representativo */
}
