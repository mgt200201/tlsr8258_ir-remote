#include "tl_common.h"
#include "hal/hal_ir.h"
#include "svc_ir.h"
#include "zb/zb_network.h"
#define APP_NV_AC_STATE 0x30
typedef struct { ir_ac_state_t state; u8 brand; } ir_nv_t;
static u8 status;
static ir_ac_state_t current = {0,24,3,0,0}, pending, queued;
static bool dirty, guard, hasQueued;
static u32 guardStarted;
static ev_timer_event_t *saveTimer;
static int32_t save_state(void *arg)
{
    (void)arg;
    if (!dirty) { saveTimer = NULL; return -1; }
    if (svc_ir_busy() || zb_network_ota_active() || zb_network_is_resetting()) return 2000;
    ir_nv_t record = { current, ir_protocol_active_brand() };
    if (nv_flashWriteNew(1,NV_MODULE_APP,APP_NV_AC_STATE,sizeof(record),(u8 *)&record)!=NV_SUCC)
        return 2000;
    dirty = FALSE; saveTimer = NULL; return -1;
}

static void commit_state(const ir_ac_state_t *state)
{
    dirty = dirty || memcmp(&current, state, sizeof(current)) != 0;
    current = *state;
    if (dirty && !saveTimer) {
        saveTimer = TL_ZB_TIMER_SCHEDULE(save_state, NULL, 2000);
    }
}
void svc_ir_init(void)
{
    if (ir_busy()) status = 3;
    ir_init(); guard = FALSE; hasQueued = FALSE;
}
void svc_ir_restore(void)
{
    ir_nv_t record;
    ir_ac_state_t legacy;
    if (nv_flashReadNew(1,NV_MODULE_APP,APP_NV_AC_STATE,sizeof(record),(u8 *)&record)==NV_SUCC) {
        const ir_protocol_t *protocol = ir_protocol_for_brand(record.brand);
        if (protocol && protocol->valid(&record.state)) {
            ir_protocol_select_brand(record.brand);
            current = record.state;
        }
    } else if (nv_flashReadNew(1,NV_MODULE_APP,APP_NV_AC_STATE,sizeof(legacy),(u8 *)&legacy)==NV_SUCC &&
               ir_protocol_active()->valid(&legacy)) {
        /* Previous 5-byte NV record: keep state, use default brand. */
        current = legacy;
    }
    pending = current;
    /* Restore the commanded state without emitting IR at boot. */
}
const ir_ac_state_t *svc_ir_state(void) { return &current; }
const ir_ac_state_t *svc_ir_working_state(void)
{
    if (hasQueued) return &queued;
    return ir_busy() ? &pending : &current;
}
bool svc_ir_apply(const ir_ac_state_t *s)
{
    const ir_protocol_t *protocol = ir_protocol_active();
    if (!protocol->valid(s) || svc_ir_busy()) return FALSE;
    u8 frame[IR_FRAME_MAX]; u16 durations[IR_DURATION_MAX];
    u8 frame_len = protocol->encode(s, frame, sizeof(frame));
    u16 count = frame_len ? protocol->waveform(frame, frame_len, durations, IR_DURATION_MAX) : 0;
    if (!count || !ir_send(durations, count)) return FALSE;
    pending = *s; status = 1; return TRUE;
}
bool svc_ir_request_state(const ir_ac_state_t *s)
{
    if (!ir_protocol_active()->valid(s)) return FALSE;
    if (svc_ir_busy()) {
        queued = *s; hasQueued = TRUE;
        return TRUE;
    }
    return svc_ir_apply(s);
}
bool svc_ir_request(bool on)
{
    ir_ac_state_t next = *svc_ir_working_state(); next.power = on;
    return svc_ir_request_state(&next);
}
bool svc_ir_set_temperature(u8 temperature)
{
    ir_ac_state_t next = *svc_ir_working_state();
    next.temperature = temperature;
    if (!ir_protocol_active()->valid(&next)) return FALSE;
    if (!next.power && !svc_ir_busy()) {
        commit_state(&next);
        return TRUE;
    }
    return svc_ir_request_state(&next);
}
bool svc_ir_target(void) { return svc_ir_working_state()->power; }
bool svc_ir_busy(void) { return ir_busy() || guard; }
u8 svc_ir_position(void) { return current.power; }
u8 svc_ir_status(void) { return status; }
u8 svc_ir_brand(void) { return ir_protocol_active_brand(); }
bool svc_ir_set_brand(u8 brand)
{
    if (!ir_protocol_for_brand(brand) || svc_ir_busy()) return FALSE;
    if (ir_protocol_active_brand() == brand) return TRUE;
    ir_protocol_select_brand(brand);
    dirty = TRUE;
    if (!saveTimer) saveTimer = TL_ZB_TIMER_SCHEDULE(save_state, NULL, 2000);
    return TRUE;
}
bool svc_ir_poll(void)
{
    s8 result = ir_poll();
    if (result) {
        guardStarted = clock_time(); guard = TRUE; status = result > 0 ? 2 : 3;
        if (result > 0) {
            commit_state(&pending);
        }
        return TRUE;
    }
    if (guard && clock_time_exceed(guardStarted,100000)) guard = FALSE;
    if (hasQueued && !svc_ir_busy()) {
        ir_ac_state_t next = queued;
        if (!next.power) {
            hasQueued = FALSE;
            commit_state(&next);
            return TRUE;
        }
        if (svc_ir_apply(&next)) hasQueued = FALSE;
    }
    /* SDK timers survive retention sleep, unlike raw clock_time() deadlines. */
    if (dirty && !saveTimer) saveTimer = TL_ZB_TIMER_SCHEDULE(save_state,NULL,2000);
    return FALSE;
}
