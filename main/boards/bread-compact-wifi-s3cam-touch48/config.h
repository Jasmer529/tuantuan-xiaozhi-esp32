#ifndef TUANTUAN_TOUCH48_CONFIG_H
#define TUANTUAN_TOUCH48_CONFIG_H

#include "../bread-compact-wifi-s3cam/config.h"

// TTP223 is powered from 3V3 and drives this pin high while touched.
#define TUANTUAN_TOUCH_GPIO GPIO_NUM_48

static_assert(TUANTUAN_TOUCH_GPIO == BUILTIN_LED_GPIO,
              "The touch variant must disable the GPIO48 status LED");
static_assert(TUANTUAN_TOUCH_GPIO != DISPLAY_MOSI_PIN &&
                  TUANTUAN_TOUCH_GPIO != DISPLAY_CLK_PIN &&
                  TUANTUAN_TOUCH_GPIO != DISPLAY_DC_PIN &&
                  TUANTUAN_TOUCH_GPIO != DISPLAY_RST_PIN &&
                  TUANTUAN_TOUCH_GPIO != DISPLAY_CS_PIN,
              "Touch GPIO conflicts with the LCD");

#endif
