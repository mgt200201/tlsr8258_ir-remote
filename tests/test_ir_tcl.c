#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ir_protocol.h"
#include "ir_tcl.h"
int main(void) {
    const ir_protocol_t *proto = ir_protocol_active();
    assert(proto && proto->name && strcmp(proto->name, "tcl112") == 0);
    assert(proto == &ir_protocol_tcl);
    assert(ir_protocol_active_brand() == IR_BRAND_TCL112);
    assert(ir_protocol_for_brand(IR_BRAND_TCL112) == &ir_protocol_tcl);
    assert(ir_protocol_for_brand(IR_BRAND_MIDEA) == NULL);
    assert(ir_protocol_for_brand(IR_BRAND_GREE) == NULL);
    assert(!ir_protocol_select_brand(IR_BRAND_MIDEA));
    assert(!ir_protocol_select_brand(IR_BRAND_MAX));
    assert(ir_protocol_select_brand(IR_BRAND_TCL112));
    assert(ir_protocol_active_brand() == IR_BRAND_TCL112);
    ir_ac_state_t s = {1,24,3,0,0};
    uint8_t b[IR_FRAME_MAX]; uint16_t d[IR_DURATION_MAX];
    /* Domestic TCL remote frame: On, Cool 24C, auto fan, swing off. */
    const uint8_t expected[] = {0x23,0xcb,0x26,0x01,0x00,0x24,0x03,0x07,0x00,0x00,0x00,0x00,0x00,0x43};
    uint8_t n = proto->encode(&s,b,sizeof(b));
    assert(n==14 && memcmp(b,expected,14)==0);
    assert(proto->encode(&s,b,13)==0);
    assert(proto->waveform(b,14,d,226)==0);
    /* Real domestic TCL remote capture: On, Cool 24C, auto fan, swing on. */
    s=(ir_ac_state_t){1,24,3,0,1};
    const uint8_t swing_on[] = {0x23,0xcb,0x26,0x01,0x00,0x24,0x03,0x07,0x38,0x00,0x00,0x00,0x00,0x7b};
    assert(proto->encode(&s,b,sizeof(b))==14 && memcmp(b,swing_on,14)==0);
    unsigned cases=0;
    const uint8_t modes[]={1,2,3,7,8}, fans[]={0,1,2,3,5};
    for (int power=0;power<2;power++) for(int temp=16;temp<=31;temp++)
    for(int mode=0;mode<5;mode++) for(int fan=0;fan<5;fan++) for(int swing=0;swing<2;swing++) {
        s=(ir_ac_state_t){power,temp,modes[mode],fans[fan],swing};
        assert(proto->valid(&s));
        assert(proto->encode(&s,b,sizeof(b))==14);
        assert(((b[5]>>2)&1)==power && 31-(b[7]&15)==temp);
        assert((b[6]&15)==modes[mode] && (b[8]&7)==fans[fan]);
        assert(((b[8]>>3)&7)==(swing?7:0));
        assert((b[8]&0xc0)==0 && b[12]==0);
        unsigned sum=0; for(int i=0;i<13;i++)sum+=b[i]; assert((sum&255)==b[13]);
        assert(proto->waveform(b,14,d,IR_DURATION_MAX)==227);
        assert(d[0]==3000 && d[1]==1650 && d[226]==500);
        for(int i=0;i<112;i++) {
            assert(d[2+2*i]==500);
            assert(d[3+2*i]==((b[i/8]>>(i%8)&1)?1050:325));
        }
        cases++;
    }
    s=(ir_ac_state_t){1,15,3,0,0};assert(!proto->valid(&s));
    s.temperature=32;assert(!proto->valid(&s));s.temperature=24;
    s.mode=0;assert(!proto->valid(&s));s.mode=3;s.fan=4;assert(!proto->valid(&s));
    s.fan=0;s.swing=2;assert(!proto->valid(&s));s.swing=0;s.power=2;assert(!proto->valid(&s));
    assert(proto->encode(&s,b,sizeof(b))==14); /* encode itself does not validate */
    printf("PASS: %u TCL112AC states, protocol registry, known vectors, LSB waveform and invalid settings\n",cases);
    return 0;
}
