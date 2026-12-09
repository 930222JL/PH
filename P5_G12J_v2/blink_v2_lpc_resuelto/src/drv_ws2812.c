#include "drv_ws2812.h"
#include "hal_ws2812.h"
#include "drv_consumo.h"
#include "board.h"

#define LUT_SIZE 256
#define DRV_MAX_LEDS 162u

typedef struct{
	uint8_t r,g,b;
} rgb_lut_t;

static uint8_t num_leds=0;
static rgb_lut_t paleta [LUT_SIZE];

/* Trama RGB que se pasa al HAL. Antes era un array de tamano variable
 * (uint8_t tira[num_leds*3]) y el compilador de Keil (armcc) los reserva con
 * malloc/free en el heap, que estaba en el mismo bloque de RAM que el buffer
 * del SPI (errata 198). Con un buffer estatico no hay malloc. El HAL copia
 * (codifica) la trama en su propio buffer antes de volver, asi que este se
 * puede reutilizar en cuanto hal_ws2812_mostrar devuelve. */
static uint8_t tira[DRV_MAX_LEDS*3];

unsigned int drv_ledstrip_iniciar(uint16_t nLeds)
{
		hal_ws2812_config_t cfg = {0};
		paleta[0].r=0;
		paleta[0].g=0;
		paleta[0].b=0;
		paleta[255].r=255;
		paleta[255].g=255;
		paleta[255].b=255;
		num_leds=0;
		if(nLeds==0 || nLeds>DRV_MAX_LEDS) return 0;

    cfg.led_type  = (uint8_t)HAL_LED_TYPE_WS2812B;
    cfg.count     = nLeds;
    cfg.data_port = (uint8_t)0;
    cfg.data_pin  = (int8_t)4;		/* P0.04 = DIN de la tira */

    cfg.spi_instance = 3;
    cfg.spi_freq_hz  = 4000000u;
    cfg.spi_mode     = 0;
    cfg.spi_sck_port = 0;
    cfg.spi_sck_pin  = 3;		/* P0.03: reloj del SPI, NO se conecta a la tira */
    cfg.spi_miso_pin = -1;
    cfg.spi_cs_pin   = -1;

		if(!hal_ws2812_iniciar(&cfg)) return 0;	/* revisar pines / que HAL se compila */
		num_leds=(uint8_t)cfg.count;

		/* Al arrancar se apaga la tira: tras un reinicio (watchdog, despertar)
		 * se queda con lo ultimo que se le envio */
		drv_ledstrip_pintar_tira(0);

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
	if(num_leds==0) return false;
	while(hal_ws2812_ocupado())drv_consumo_esperar();
	for(uint16_t i=0;i<num_leds*3u;i+=3){
		tira[i]=paleta[index].r;
		tira[i+1]=paleta[index].g;
		tira[i+2]=paleta[index].b;
	}
	return hal_ws2812_mostrar(tira,(uint16_t)(num_leds*3u));
}

bool drv_ledstrip_mostrar(uint8_t *datos,uint16_t size)
{
		uint16_t pos=0;
		if(num_leds==0 || datos==0 || size!=num_leds)return false;
		while(hal_ws2812_ocupado())drv_consumo_esperar();
		for(uint16_t i=0;i<num_leds*3u;i+=3){
			tira[i]=paleta[datos[pos]].r;
			tira[i+1]=paleta[datos[pos]].g;
			tira[i+2]=paleta[datos[pos]].b;
			pos++;
		}
    return hal_ws2812_mostrar(tira,(uint16_t)(num_leds*3u));
}

bool drv_ledstrip_ocupado(void)
{
    return hal_ws2812_ocupado();
}
