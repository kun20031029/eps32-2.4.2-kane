#ifndef _BOARD_CONFIG_H_
#define _BOARD_CONFIG_H_

#include <driver/gpio.h>

#define AUDIO_INPUT_SAMPLE_RATE  24000
#define AUDIO_OUTPUT_SAMPLE_RATE 24000

#define AUDIO_INPUT_REFERENCE true

#define AUDIO_I2S_GPIO_MCLK GPIO_NUM_41
#define AUDIO_I2S_GPIO_WS   GPIO_NUM_39
#define AUDIO_I2S_GPIO_BCLK GPIO_NUM_40
#define AUDIO_I2S_GPIO_DIN  GPIO_NUM_42
#define AUDIO_I2S_GPIO_DOUT GPIO_NUM_38

#define AUDIO_CODEC_PA_PIN      GPIO_NUM_NC
#define AUDIO_CODEC_I2C_SDA_PIN GPIO_NUM_13
#define AUDIO_CODEC_I2C_SCL_PIN GPIO_NUM_12
#define AUDIO_CODEC_ES8311_ADDR ES8311_CODEC_DEFAULT_ADDR
#define AUDIO_CODEC_ES7210_ADDR 0x82

#define BUILTIN_LED_GPIO GPIO_NUM_2
#define BOOT_BUTTON_GPIO GPIO_NUM_0

#define DISPLAY_BACKLIGHT_PIN           GPIO_NUM_45
#define DISPLAY_SCLK_PIN                GPIO_NUM_48
#define DISPLAY_MOSI_PIN                GPIO_NUM_47
#define DISPLAY_CS_PIN                  GPIO_NUM_NC
#define DISPLAY_DC_PIN                  GPIO_NUM_21
#define DISPLAY_RESET_PIN               GPIO_NUM_14
#define DISPLAY_SPI_SCLK_HZ             (20 * 1000 * 1000)
#define DISPLAY_WIDTH                   240
#define DISPLAY_HEIGHT                  320
#define DISPLAY_MIRROR_X                false
#define DISPLAY_MIRROR_Y                false
#define DISPLAY_SWAP_XY                 false
#define DISPLAY_INVERT_COLOR            true
#define DISPLAY_RGB_ORDER               LCD_RGB_ELEMENT_ORDER_RGB
#define DISPLAY_OFFSET_X                0
#define DISPLAY_OFFSET_Y                0
#define DISPLAY_BACKLIGHT_OUTPUT_INVERT false
#define DISPLAY_SPI_MODE                3

#define ML307_RX_PIN GPIO_NUM_44
#define ML307_TX_PIN GPIO_NUM_43

// IR LED driver output (RMT TX). Placeholder pin: change it once the IR LED
// module (LED + S8050 + resistors) is actually wired up.
#define IR_TX_GPIO GPIO_NUM_4

#endif  // _BOARD_CONFIG_H_
