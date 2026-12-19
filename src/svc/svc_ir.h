#pragma once
#include "types.h"
#include "ir_protocol.h"
void svc_ir_init(void);
void svc_ir_restore(void);
bool svc_ir_request(bool on);
bool svc_ir_request_state(const ir_ac_state_t *state);
bool svc_ir_set_temperature(u8 temperature);
bool svc_ir_apply(const ir_ac_state_t *state);
const ir_ac_state_t *svc_ir_state(void);
const ir_ac_state_t *svc_ir_working_state(void);
bool svc_ir_target(void);
bool svc_ir_busy(void);
bool svc_ir_poll(void);
u8 svc_ir_position(void);
u8 svc_ir_status(void);
u8 svc_ir_brand(void);
bool svc_ir_set_brand(u8 brand);
