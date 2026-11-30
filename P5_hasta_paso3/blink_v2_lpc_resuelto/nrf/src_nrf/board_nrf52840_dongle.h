#ifndef BOARD_NRF
#define BOARD_NRF

// BOARD_PCA10059

/** @brief Macro for mapping port and pin numbers to values understandable for nrf_gpio functions. */
#define NRF_GPIO_PIN_MAP(port, pin) (((port) << 5) | ((pin) & 0x1F))

// LED definitions for PCA10059
// Each LED color is considered a separate LED
#define LEDS_NUMBER    4

#define LED1_G         NRF_GPIO_PIN_MAP(0,6)
#define LED2_R         NRF_GPIO_PIN_MAP(0,8)
#define LED2_G         NRF_GPIO_PIN_MAP(1,9)
#define LED2_B         NRF_GPIO_PIN_MAP(0,12)

#define LED_1          LED1_G
#define LED_2          LED2_R
#define LED_3          LED2_G
#define LED_4          LED2_B

#define LEDS_ACTIVE_STATE 0

#define LEDS_LIST { LED_1, LED_2, LED_3, LED_4 }

#if 0 // Botones

// There is only one button for the application
// as the second button is used for a RESET.
#define BUTTONS_NUMBER 1

#define BUTTON_1       NRF_GPIO_PIN_MAP(1,6)
#define BUTTON_PULL    1 //poner pullup interno a los botones

#define BUTTONS_ACTIVE_STATE 0

#define BUTTONS_LIST { BUTTON_1 }
#endif //botonos


// TIRA DE LEDs WS2812B (P5)
// Pin de datos (DIN de la tira). Ajustar al cableado real de la maqueta.
// OJO: la tira se alimenta a 5V y el nRF saca 3.3V; suele funcionar pero
// si hay parpadeos o colores erroneos hace falta un adaptador de nivel.
#ifndef LEDSTRIP_PIN
#define LEDSTRIP_PIN         NRF_GPIO_PIN_MAP(0,13)
#endif
// Pin que se asigna a SCK del SPIM (obligatorio configurarlo, queda sin conectar)
#ifndef LEDSTRIP_SPI_SCK_PIN
#define LEDSTRIP_SPI_SCK_PIN NRF_GPIO_PIN_MAP(0,15)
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
