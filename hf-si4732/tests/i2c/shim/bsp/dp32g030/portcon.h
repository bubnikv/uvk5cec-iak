#include_next "bsp/dp32g030/portcon.h"
#include "hostlog.h"
#undef PORTCON_PORTA_IE
#undef PORTCON_PORTA_OD
#define PORTCON_PORTA_IE (*host_reg(&host_ie, "IE"))
#define PORTCON_PORTA_OD (*host_reg(&host_od, "OD"))
