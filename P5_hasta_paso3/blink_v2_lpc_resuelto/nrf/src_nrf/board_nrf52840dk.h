#ifndef BOARD_NRF
#define BOARD_NRF

// BOARD_PCA10056

/** @brief Macro for mapping port and pin numbers to values understandable for nrf_gpio functions. */
#define NRF_GPIO_PIN_MAP(port, pin) (((port) << 5) | ((pin) & 0x1F))

// LEDs definitiones para nRF52480 DK, PCA10056 en nRF SDK
#define LEDS_NUMBER    4

#define LED_1          NRF_GPIO_PIN_MAP(0,13)
#define LED_2          NRF_GPIO_PIN_MAP(0,14)
#define LED_3          NRF_GPIO_PIN_MAP(0,15)
#define LED_4          NRF_GPIO_PIN_MAP(0,16)

#define LEDS_ACTIVE_STATE 0

#define LEDS_LIST { LED_1, LED_2, LED_3, LED_4 }

// Botones
#define BUTTONS_NUMBER 4

#define BUTTON_1       NRF_GPIO_PIN_MAP(0,11)
#define BUTTON_2       NRF_GPIO_PIN_MAP(0,12)
#define BUTTON_3       NRF_GPIO_PIN_MAP(0,24)
#define BUTTON_4       NRF_GPIO_PIN_MAP(0,25)

#define BUTTON_PULL    1 //poner pullup interno a los botones

#define BUTTONS_ACTIVE_STATE 0

#define BUTTONS_LIST { BUTTON_1, BUTTON_2, BUTTON_3, BUTTON_4 }

// MONITORES
#define MONITOR_NUMBER 4

#define MONITOR1       NRF_GPIO_PIN_MAP(0,28)
#define MONITOR2       NRF_GPIO_PIN_MAP(0,29)
#define MONITOR3       NRF_GPIO_PIN_MAP(0,30)
#define MONITOR4       NRF_GPIO_PIN_MAP(0,31)

#define MONITOR_LIST {MONITOR1, MONITOR2, MONITOR3, MONITOR4}

// TIRA DE LEDs WS2812B (P5)
// Pin de datos (DIN de la tira): P0.04, como en el ejemplo del profesor (WS2812_PH_2026).
// OJO: la tira se alimenta a 5V y el nRF saca 3.3V; suele funcionar pero
// si hay parpadeos o colores erroneos hace falta un adaptador de nivel.
#ifndef LEDSTRIP_PIN
#define LEDSTRIP_PIN         NRF_GPIO_PIN_MAP(0,4)
#endif
// Pin asignado a SCK del SPIM (obligatorio configurarlo): P0.03, NO se conecta a la tira
#ifndef LEDSTRIP_SPI_SCK_PIN
#define LEDSTRIP_SPI_SCK_PIN NRF_GPIO_PIN_MAP(0,3)
#endif
// Numero de LEDs de la tira: 5 (desarrollo), 81 o 162 (maquetas)
#ifndef LEDSTRIP_NUM_LEDS
#define LEDSTRIP_NUM_LEDS    5
#endif
// Metodo de transmision (LEDSTRIP_TX_GPIO, LEDSTRIP_TX_SPI_DMA, LEDSTRIP_TX_MOCK)
#ifndef LEDSTRIP_TX
#define LEDSTRIP_TX          LEDSTRIP_TX_SPI_DMA
#endif
// Tiempo de reset/latch en us (WS2812B: >50us segun datasheet; 300 da margen a variantes tipo WS2813)
#ifndef LEDSTRIP_RESET_US
#define LEDSTRIP_RESET_US    300
#endif
// Brillo global inicial (0..255). Bajo por defecto: 162 LEDs blancos pueden pedir ~10A.
#ifndef LEDSTRIP_BRILLO_INICIAL
#define LEDSTRIP_BRILLO_INICIAL 32
#endif

#endif
