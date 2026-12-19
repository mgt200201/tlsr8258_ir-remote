#include "tl_common.h"
#include "hal/hal_ir.h"
#include "svc_ir.h"
#include "zb/zb_network.h"
#define APP_NV_AC_STATE 0x30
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
    if (nv_flashWriteNew(1,NV_MODULE_APP,APP_NV_AC_STATE,sizeof(current),(u8 *)&current)!=NV_SUCC)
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
    ir_ac_state_t saved;
    if (nv_flashReadNew(1,NV_MODULE_APP,APP_NV_AC_STATE,sizeof(saved),(u8 *)&saved)==NV_SUCC &&
        ir_tcl_valid(&saved)) current = saved;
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
    if (!ir_tcl_valid(s) || svc_ir_busy()) return FALSE;
    u8 bytes[14]; u16 durations[227];
    ir_tcl_encode(s,bytes); ir_tcl_waveform(bytes,durations);
    if (!ir_send(durations,227)) return FALSE;
    pending = *s; status = 1; return TRUE;
}
bool svc_ir_request_state(const ir_ac_state_t *s)
{
    if (!ir_tcl_valid(s)) return FALSE;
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
    if (!ir_tcl_valid(&next)) return FALSE;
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
