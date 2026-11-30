/* *****************************************************************************
 * hal_ws2812_spi_nrf.c: tira WS2812B por SPIM2 + EasyDMA (nRF52840).
 *
 * La CPU codifica el fotograma en un buffer propio en RAM (cada bit WS2812 = 5
 * bits SPI a 4 Mbit/s, ver hal_ws2812_spi_codec.h), arranca la transferencia y
 * sigue ejecutando. Al terminar el DMA, la IRQ de SPIM2 libera el HAL e invoca
 * el callback. Temporizacion generada por hardware: no depende del compilador ni
 * de las IRQ.
 *
 * Notas de diseno:
 *   - SPIM2 (max 8 MHz) en vez de SPIM3: evita la errata de SPIM3 con EasyDMA.
 *   - El buffer DMA es propio del HAL (el contrato permite al llamador reutilizar
 *     su framebuffer en cuanto vuelve hal_ws2812_enviar).
 *   - El buffer termina con bytes a 0 (reset/latch): deja MOSI a nivel bajo.
 *   - SCK es obligatorio en el SPIM; se asigna a un pin libre sin conectar.
 *   - Tabla de 256x5 bytes (1280 B de RAM) para codificar sin bucles de bits.
 * ****************************************************************************/
#include "board.h"

#if LEDSTRIP_TX == LEDSTRIP_TX_SPI_DMA

#include <nrf.h>
#include "hal_ws2812.h"
#include "hal_ws2812_spi_codec.h"
#include "hal_irq.h"

#define SPI_RESET_BYTES  WS2812_SPI_BYTES_RESET(LEDSTRIP_RESET_US)
#define SPI_BUF_BYTES    (LEDSTRIP_NUM_LEDS * WS2812_SPI_BYTES_POR_LED + SPI_RESET_BYTES)
#define PSEL_NO_CONECTADO 0xFFFFFFFFu

#define PUERTO(pin) (((pin) >> 5) ? NRF_P1 : NRF_P0)
#define BIT_PIN(pin) (1UL << ((pin) & 0x1Fu))

static hal_ws2812_cb_fin_t s_cb;
static volatile bool s_ocupado;
static uint8_t s_tabla[256][5];
static uint8_t s_buf[SPI_BUF_BYTES];      /* en RAM (EasyDMA no lee de flash) */

/* Pin como salida a nivel bajo (requisito antes de habilitar el SPIM) */
static void pin_salida_bajo(uint32_t pin){
	PUERTO(pin)->OUTCLR = BIT_PIN(pin);
	PUERTO(pin)->PIN_CNF[pin & 0x1Fu] =
		(GPIO_PIN_CNF_DIR_Output       << GPIO_PIN_CNF_DIR_Pos)   |
		(GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos) |
		(GPIO_PIN_CNF_PULL_Disabled    << GPIO_PIN_CNF_PULL_Pos)  |
		(GPIO_PIN_CNF_DRIVE_S0S1       << GPIO_PIN_CNF_DRIVE_Pos);
}

bool hal_ws2812_iniciar(hal_ws2812_cb_fin_t cb_fin){
	s_cb = cb_fin;
	s_ocupado = false;
	ws2812_spi_generar_tabla(s_tabla);
	for(uint32_t i=0;i<SPI_BUF_BYTES;i++) s_buf[i] = 0;

	pin_salida_bajo(LEDSTRIP_PIN);
	pin_salida_bajo(LEDSTRIP_SPI_SCK_PIN);

	NRF_SPIM2->ENABLE        = SPIM_ENABLE_ENABLE_Disabled << SPIM_ENABLE_ENABLE_Pos;
	NRF_SPIM2->PSEL.SCK      = LEDSTRIP_SPI_SCK_PIN;
	NRF_SPIM2->PSEL.MOSI     = LEDSTRIP_PIN;
	NRF_SPIM2->PSEL.MISO     = PSEL_NO_CONECTADO;
	NRF_SPIM2->FREQUENCY     = SPIM_FREQUENCY_FREQUENCY_M4;              /* 4 Mbit/s */
	NRF_SPIM2->CONFIG        = (SPIM_CONFIG_ORDER_MsbFirst << SPIM_CONFIG_ORDER_Pos) |
	                           (SPIM_CONFIG_CPHA_Leading   << SPIM_CONFIG_CPHA_Pos)  |
	                           (SPIM_CONFIG_CPOL_ActiveHigh << SPIM_CONFIG_CPOL_Pos);
	NRF_SPIM2->ORC           = 0;
	NRF_SPIM2->RXD.PTR       = (uint32_t)s_buf;                          /* sin recepcion */
	NRF_SPIM2->RXD.MAXCNT    = 0;
	NRF_SPIM2->TXD.LIST      = 0;
	NRF_SPIM2->SHORTS        = 0;

	NRF_SPIM2->INTENCLR      = 0xFFFFFFFFu;
	NRF_SPIM2->EVENTS_END    = 0;
	NRF_SPIM2->INTENSET      = SPIM_INTENSET_END_Enabled << SPIM_INTENSET_END_Pos;
	NVIC_ClearPendingIRQ(SPIM2_SPIS2_SPI2_IRQn);
	NVIC_EnableIRQ(SPIM2_SPIS2_SPI2_IRQn);

	NRF_SPIM2->ENABLE        = SPIM_ENABLE_ENABLE_Enabled << SPIM_ENABLE_ENABLE_Pos;
	return true;
}

bool hal_ws2812_enviar(const uint8_t *rgb, uint32_t n_leds){
	/* test-and-set atomico de 's_ocupado' (la IRQ de fin lo borra) */
	uint32_t estado = hal_irq_estado();
	hal_irq_desactivar();
	if(s_ocupado){ hal_irq_activar(estado); return false; }
	s_ocupado = true;
	hal_irq_activar(estado);

	if(n_leds > LEDSTRIP_NUM_LEDS) n_leds = LEDSTRIP_NUM_LEDS;
	uint32_t usados = ws2812_spi_codificar(s_tabla, rgb, n_leds, s_buf);
	for(uint32_t i=0;i<SPI_RESET_BYTES;i++) s_buf[usados+i] = 0;         /* reset/latch */

	NRF_SPIM2->EVENTS_END = 0;
	NRF_SPIM2->TXD.PTR    = (uint32_t)s_buf;
	NRF_SPIM2->TXD.MAXCNT = usados + SPI_RESET_BYTES;
	NRF_SPIM2->TASKS_START = 1;                                           /* el DMA hace el resto */
	return true;
}

bool hal_ws2812_ocupado(void){ return s_ocupado; }

/* IRQ de fin de transferencia (END = TX y RX terminados) */
void SPIM2_SPIS2_SPI2_IRQHandler(void){
	if(NRF_SPIM2->EVENTS_END){
		NRF_SPIM2->EVENTS_END = 0;
		volatile uint32_t relectura = NRF_SPIM2->EVENTS_END;              /* asegura el borrado */
		(void)relectura;
		s_ocupado = false;
		if(s_cb) s_cb();
	}
}

#else
typedef int spi_nrf_unidad_vacia_t;   /* evita una unidad de traduccion vacia */
#endif /* LEDSTRIP_TX_SPI_DMA */
