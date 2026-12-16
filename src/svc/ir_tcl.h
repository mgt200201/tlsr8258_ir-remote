#pragma once
#ifdef IR_HOST_TEST
#include <stdint.h>
#else
#include "app_types.h"
#endif
typedef struct { uint8_t power, temperature, mode, fan, swing; } ir_ac_state_t;
int ir_tcl_valid(const ir_ac_state_t *state);
void ir_tcl_encode(const ir_ac_state_t *state, uint8_t bytes[14]);
uint16_t ir_tcl_waveform(const uint8_t bytes[14], uint16_t durations[227]);
