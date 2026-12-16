#include "tl_common.h"
#include "hal_battery.h"
/* Regulated VDD is not battery voltage. No battery ADC divider in schematic. */
u16 battery_read_mv(void) { return 0; }
