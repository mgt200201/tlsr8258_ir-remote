#include <assert.h>
#include <stdio.h>
#include "tl_common.h"
#include "hal/hal_ir.h"
#include "svc/svc_ir.h"
u8 reg_dma_chn_en, irqStatus;
u32 now;
int output,mux,starts,stops,writes,nvFailure;
void *dmaAddress;
u16 period,duty,shadowPeriod;
ev_timer_event_t timer;
static bool ota;
static ir_ac_state_t saved;
bool zb_network_ota_active(void) { return ota; }
bool zb_network_is_resetting(void) { return false; }
ev_timer_event_t *schedule(int32_t (*fn)(void *),void *arg,u32 ms) {
    (void)arg;assert(ms==2000);timer.callback=fn;return &timer;
}
int nv_flashReadNew(int a,int b,int c,int len,u8 *buf) {
    (void)a;(void)b;(void)c;(void)len;(void)buf;return 1;
}
int nv_flashWriteNew(int a,int b,int c,int len,u8 *buf) {
    (void)a;(void)b;assert(c==0x30);assert(len==6);writes++;
    if(nvFailure)return 1;memcpy(&saved,buf,5);return NV_SUCC;
}
int main(void) {
    svc_ir_init();svc_ir_restore();assert(!svc_ir_busy()&&mux==AS_GPIO&&output==0&&starts==0);
    assert(svc_ir_brand()==IR_BRAND_TCL112);
    assert(svc_ir_set_brand(IR_BRAND_TCL112));
    assert(!svc_ir_set_brand(IR_BRAND_MIDEA));
    assert(!svc_ir_set_brand(IR_BRAND_GREE));
    assert(svc_ir_brand()==IR_BRAND_TCL112);
    assert(!svc_ir_set_temperature(15));
    assert(!svc_ir_set_temperature(32));
    assert(svc_ir_set_temperature(26));
    assert(svc_ir_state()->temperature == 26 && !svc_ir_position() && starts == 0);
    assert(timer.callback(NULL) == -1 && saved.power == 0 && saved.temperature == 26);
    writes = 0;
    u16 invalid[]={0};assert(!ir_send(invalid,1));
    assert(!ir_send(invalid,255));
    assert(svc_ir_request(true));assert(svc_ir_busy());
    assert(svc_ir_position()==0 && svc_ir_target()==1 && svc_ir_status()==1);
    assert(period==211 && duty==70 && shadowPeriod==8 && mux==AS_PWM0);
    const u32 *length=dmaAddress;const u16 *wave=(const u16 *)(length+1);
    assert(*length==454 && (wave[0]&0x8000) && (wave[1]&0x4000) && !(wave[1]&0x8000));
    assert((wave[0]&0x3fff)==114 && (wave[1]&0x3fff)==1650);
    /* Writes arriving during TX or the 100 ms gap are queued and coalesced. */
    assert(svc_ir_set_temperature(27));
    irqStatus=2;assert(svc_ir_poll());assert(svc_ir_position()==1&&svc_ir_status()==2);
    assert(output==0&&mux==AS_GPIO&&writes==0);
    now+=100001;svc_ir_poll();
    assert(starts==2&&ir_busy());
    irqStatus=2;assert(svc_ir_poll());
    assert(svc_ir_state()->temperature==27&&svc_ir_position()==1&&svc_ir_status()==2);
    now+=100001;svc_ir_poll();assert(!svc_ir_busy());
    /* Retention wake can reset raw clock time; SDK timer still commits state. */
    now=0;svc_ir_init();assert(svc_ir_status()==2);
    ota=true;assert(timer.callback(NULL)==2000&&writes==0);
    ota=false;nvFailure=1;assert(timer.callback(NULL)==2000&&writes==1);
    nvFailure=0;assert(timer.callback(NULL)==-1&&saved.power==1&&saved.temperature==27);
    assert(svc_ir_set_temperature(28));
    assert(svc_ir_state()->temperature==27 && svc_ir_busy());
    irqStatus=2;assert(svc_ir_poll());
    assert(svc_ir_state()->temperature==28 && svc_ir_position()==1);
    now+=100001;svc_ir_poll();assert(!svc_ir_busy());
    assert(svc_ir_request(false));now+=500001;
    assert(svc_ir_poll());assert(svc_ir_status()==3&&svc_ir_position()==1);
    assert(output==0&&mux==AS_GPIO&&!ir_busy());
    now+=100001;svc_ir_poll();assert(!svc_ir_busy());
    assert(svc_ir_request(false));svc_ir_init();assert(!ir_busy()&&svc_ir_status()==3);
    puts("PASS: DMA, queued/coalesced commands, timeout rollback, busy rejection, NV, OTA and on/off setpoint handling");
}
