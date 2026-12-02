#include "drv_ws2812.h"
#include "hal_ws2812_spi.h"
#include "board.h" 

#define LUT_SIZE 256

typedef struct{
	uint8_t r,g,b;
} rgb_lut_t;

static uint8_t num_leds;
static rgb_lut_t paleta [LUT_SIZE];

unsigned int drv_ledstrip_iniciar(uint16_t nLeds)
{
		paleta[0].r=0;
		paleta[0].g=0;
		paleta[0].b=0;
		paleta[255].r=255;
		paleta[255].g=255;
		paleta[255].b=255;
    hal_ws2812_config_t cfg = {0};
    cfg.led_type  = (uint8_t)HAL_LED_TYPE_WS2812B;
    cfg.count     = nLeds;
    cfg.data_port = (uint8_t)0;
    cfg.data_pin  = (int8_t)4;

#ifdef WS2812_SPI_DMA
    cfg.spi_instance = 3;
    cfg.spi_freq_hz  = 4000000u;
    cfg.spi_mode     = 0;
    cfg.spi_sck_port = 0;
    cfg.spi_sck_pin  = 3;
    cfg.spi_miso_pin = -1;
    cfg.spi_cs_pin   = -1;
#else
    cfg.spi_sck_pin  = -1;
    cfg.spi_miso_pin = -1;
    cfg.spi_cs_pin   = -1;
#endif

		hal_ws2812_spi_iniciar(&cfg);
		num_leds=cfg.count;
		
    return cfg.count;
}

bool drv_ledstrip_asignar_color(uint8_t i, uint8_t r, uint8_t g, uint8_t b){
	if(i<1 || i>254)return false;
	paleta[i].r=r;
	paleta[i].g=g;
	paleta[i].b=b;
	return true;
}

bool drv_ledstrip_pintar_tira(uint8_t index){
	uint8_t tira[num_leds*3];
	for(uint16_t i=0;i<num_leds*3;i+=3){
		tira[i]=paleta[index].r;
		tira[i+1]=paleta[index].g;
		tira[i+2]=paleta[index].b;
	}
	return hal_ws2812_spi_mostrar(tira,sizeof(tira));
}

bool drv_ledstrip_mostrar(uint8_t *datos,uint16_t size)
{
		uint8_t pos=0;
		uint8_t tira[num_leds*3];
		if(size!=num_leds)return false;
		for(uint16_t i=0;i<num_leds*3;i+=3){
			tira[i]=paleta[datos[pos]].r;
			tira[i+1]=paleta[datos[pos]].g;
			tira[i+2]=paleta[datos[pos]].b;
			pos++;
		}
    return hal_ws2812_spi_mostrar(tira,(num_leds*3));
}

bool drv_ledstrip_ocupado(void)
{
    return hal_ws2812_spi_ocupado();
}
