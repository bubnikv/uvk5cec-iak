#include_next "bsp/dp32g030/gpio.h"
#include "hostlog.h"
#undef GPIOA
#define GPIOA (host_gpioa_access())
