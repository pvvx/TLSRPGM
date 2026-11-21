
#pragma once

#include "app_config.h"
#include "compiler.h"
#include "types.h"
#include "bit.h"
#include "register_8258.h"
#include "gpio_8258.h"

#define GPIO_RESET		GPIO_PD3
/* GPIO_POWER:
 * PA<5:7>, PB<0:3>: maximum=8mA (“DS”=1), minimum=4mA (“DS”=0)
 * PB<4:7>: maximum=16mA (“DS”=1), minimum=12mA (“DS”=0)
 * Other GPIOs (PA<0:4>, PC<0:7> and PD<0:7>): maximum=4mA (“DS”=1), minimum=2mA (“DS”=0)
 */
#define GPIO_POWER 		GPIO_PB4

//-------- Options -------------//

#define USE_SWIRE_SPI	1
#define USE_IO_CRC		1

#include "main.h"




