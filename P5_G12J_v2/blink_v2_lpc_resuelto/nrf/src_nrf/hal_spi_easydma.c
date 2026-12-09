#include "hal_spi_easydma.h"
#include "hal_gpio.h"
#include <nrf.h>

static volatile bool s_spi_busy=false;
static bool inicializado=false;
static hal_spi_easydma_callback_t s_cb;

bool hal_spi_easydma_iniciar(const hal_spi_easydma_config_t *cfg, hal_spi_easydma_callback_t callback){
	if (cfg == 0 || callback == 0) return false;
	if (cfg->instance != 3u || cfg->frequency_hz != 4000000u || cfg->mode != 0u)return false;
	if (cfg->sck_port > 1u || cfg->mosi_port > 1u) return false;
	if (cfg->sck_pin < 0 || cfg->sck_pin > 31) return false;
	if (cfg->mosi_pin < 0 || cfg->mosi_pin > 31) return false;
	if (cfg->sck_port == cfg->mosi_port && cfg->sck_pin == cfg->mosi_pin)return false;
	if (cfg->miso_pin != HAL_SPI_PIN_UNUSED || cfg->cs_pin != HAL_SPI_PIN_UNUSED)return false;
	if (s_spi_busy) return false;
	s_cb=callback;
	
	NRF_SPIM3->ENABLE=0;
	NRF_SPIM3->PSEL.SCK = ((cfg->sck_port << 5) | (cfg->sck_pin));
	NRF_SPIM3->PSEL.MOSI = ((cfg->mosi_port << 5) | cfg->mosi_pin);
	hal_gpio_sentido(((cfg->sck_port << 5) | cfg->sck_pin),HAL_GPIO_PIN_DIR_OUTPUT);
	hal_gpio_sentido(((cfg->mosi_port << 5) | (cfg->mosi_pin)),HAL_GPIO_PIN_DIR_OUTPUT);
	NRF_SPIM3->PSEL.MISO =(cfg->miso_pin);
	NRF_SPIM3->PSEL.CSN = (cfg->cs_pin);
	
	NRF_SPIM3->CONFIG = 0u;
	NRF_SPIM3->FREQUENCY=0x40000000;
	NRF_SPIM3->ORC = 0u;
	NRF_SPIM3->SHORTS = 0u;
	NRF_SPIM3->RXD.PTR = 0u;                 
	NRF_SPIM3->RXD.MAXCNT = 0u;
	NRF_SPIM3->RXD.LIST = 0u;
	NRF_SPIM3->TXD.PTR = 0u;
	NRF_SPIM3->TXD.MAXCNT = 0u;
	NRF_SPIM3->TXD.LIST = 0u;
	
	NRF_SPIM3->EVENTS_END = 0u;
  NRF_SPIM3->INTENCLR = 0xFFFFFFFFu;
	NRF_SPIM3->INTENSET= (1<<6);
	NVIC_ClearPendingIRQ(SPIM3_IRQn);
	NVIC_EnableIRQ(SPIM3_IRQn);
	NRF_SPIM3->ENABLE = 7;
	inicializado=true;
	return true;
}

bool hal_spi_easydma_transmitir(const uint8_t *buffer_ram, uint16_t bytes){
	if (!inicializado || buffer_ram == 0 || bytes == 0u || s_spi_busy)return false;
	s_spi_busy=true;
	NRF_SPIM3->EVENTS_END=0;
	NRF_SPIM3->TXD.PTR = (uint32_t)(uintptr_t)buffer_ram;
	NRF_SPIM3->TXD.MAXCNT = (uint32_t)bytes;
	NRF_SPIM3->TASKS_START = 1u;
	return true;
}

bool hal_spi_easydma_busy(void)
{
    return s_spi_busy;
}


void SPIM3_IRQHandler(void){
	if(NRF_SPIM3->EVENTS_END!=0){
		NRF_SPIM3->EVENTS_END=0;
		s_spi_busy=false;
		if(s_cb)s_cb();
	}
}