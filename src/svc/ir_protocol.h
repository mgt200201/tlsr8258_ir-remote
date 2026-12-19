#pragma once
#ifdef IR_HOST_TEST
#include <stdint.h>
#include <stdbool.h>
#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif
#else
#include "app_types.h"
#endif

/* Canonical A/C state shared by all protocol drivers and the Zigbee layer.
 * mode: 1 heat, 2 dry, 3 cool, 7 fan_only, 8 auto
 * fan:  0 auto, 1 quiet, 2 low, 3 medium, 5 high
 * swing: 0 off, 1 on
 * temperature: integer degrees Celsius.
 * A new brand driver translates these canonical values to its own wire format. */
typedef struct
{
    uint8_t power, temperature, mode, fan, swing;
} ir_ac_state_t;

#define IR_FRAME_MAX 32u
#define IR_DURATION_MAX 254u

/* Brand IDs exposed through private cluster attribute 0xFC12/0x1005.
 * Only drivers registered in ir_protocol.c are selectable; reserved IDs
 * keep the numbering stable for future brands. */
typedef enum
{
    IR_BRAND_TCL112 = 0,   /* TCL 112-bit (implemented) */
    IR_BRAND_MIDEA = 1,    /* reserved */
    IR_BRAND_GREE = 2,     /* reserved */
    IR_BRAND_MAX
} ir_brand_t;

/* Protocol driver interface (one instance per A/C brand/family).
 * - valid: check canonical state is representable by this protocol.
 * - encode: state -> protocol wire frame, returns frame length in bytes (0 on error).
 * - waveform: wire frame -> alternating mark/space durations in microseconds
 *   starting with a mark, returns segment count (0 on error). */
typedef struct ir_protocol
{
    const char *name;
    bool (*valid)(const ir_ac_state_t *state);
    uint8_t (*encode)(const ir_ac_state_t *state, uint8_t *frame, uint8_t max_len);
    uint16_t (*waveform)(const uint8_t *frame, uint8_t frame_len, uint16_t *durations, uint16_t max_count);
} ir_protocol_t;

const ir_protocol_t *ir_protocol_active(void);
const ir_protocol_t *ir_protocol_for_brand(uint8_t brand);
uint8_t ir_protocol_active_brand(void);
bool ir_protocol_select_brand(uint8_t brand);
