#pragma once
#include "types.h"
void ir_init(void);
bool ir_send(const u16 *durations, u16 count);
bool ir_busy(void);
s8 ir_poll(void);
