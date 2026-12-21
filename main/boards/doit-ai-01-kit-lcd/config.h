#ifndef _BOARD_CONFIG_H_
#define _BOARD_CONFIG_H_

#include <driver/gpio.h>

// Кнопки (из конструктора FUN_00779c28)
#define BOOT_BUTTON_GPIO        GPIO_NUM_6
#define VOLUME_UP_BUTTON_GPIO   GPIO_NUM_8
#define VOLUME_DOWN_BUTTON_GPIO GPIO_NUM_9

// Аудиочип VB6824: динамик, микрофон и кодовое слово "Jarvis" (0x15 = 21, 0x14 = 20)
#define CODEC_TX_GPIO           GPIO_NUM_21
#define CODEC_RX_GPIO           GPIO_NUM_20

// Дисплей JD9853 (из FUN_007795e0, FUN_00779c28, FUN_00779124)
#define DISPLAY_BACKLIGHT_PIN   GPIO_NUM_5
#define DISPLAY_MOSI_PIN        GPIO_NUM_1
#define DISPLAY_CLK_PIN         GPIO_NUM_3
#define DISPLAY_DC_PIN          GPIO_NUM_10
#define DISPLAY_RST_PIN         GPIO_NUM_2
#define DISPLAY_CS_PIN          GPIO_NUM_11

#define DISPLAY_WIDTH           240
#define DISPLAY_HEIGHT          296
#define DISPLAY_MIRROR_X        false
#define DISPLAY_MIRROR_Y        false
#define DISPLAY_SWAP_XY         false
#define DISPLAY_INVERT_COLOR    false
#define DISPLAY_RGB_ORDER       LCD_RGB_ELEMENT_ORDER_RGB
#define DISPLAY_OFFSET_X        24
#define DISPLAY_OFFSET_Y        0
#define DISPLAY_BACKLIGHT_OUTPUT_INVERT false

// Контроль питания и батареи (из FUN_00779b8e)
#define BATTERY_ADC_PIN         GPIO_NUM_7

#endif // _BOARD_CONFIG_H_


