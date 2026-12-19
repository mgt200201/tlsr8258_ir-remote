#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ir_tcl.h"
int main(void) {
    ir_ac_state_t s = {1,24,3,0,0};
    uint8_t b[14]; uint16_t d[227];
    /* Domestic TCL remote frame: On, Cool 24C, auto fan, swing off. */
    const uint8_t expected[] = {0x23,0xcb,0x26,0x01,0x00,0x24,0x03,0x07,0x00,0x00,0x00,0x00,0x00,0x43};
    ir_tcl_encode(&s,b); assert(memcmp(b,expected,14)==0);
    /* Real domestic TCL remote capture: On, Cool 24C, auto fan, swing on. */
    s=(ir_ac_state_t){1,24,3,0,1};
    const uint8_t swing_on[] = {0x23,0xcb,0x26,0x01,0x00,0x24,0x03,0x07,0x38,0x00,0x00,0x00,0x00,0x7b};
    ir_tcl_encode(&s,b); assert(memcmp(b,swing_on,14)==0);
    unsigned cases=0;
    const uint8_t modes[]={1,2,3,7,8}, fans[]={0,1,2,3,5};
    for (int power=0;power<2;power++) for(int temp=16;temp<=31;temp++)
    for(int mode=0;mode<5;mode++) for(int fan=0;fan<5;fan++) for(int swing=0;swing<2;swing++) {
        s=(ir_ac_state_t){power,temp,modes[mode],fans[fan],swing};
        assert(ir_tcl_valid(&s)); ir_tcl_encode(&s,b);
        assert(((b[5]>>2)&1)==power && 31-(b[7]&15)==temp);
        assert((b[6]&15)==modes[mode] && (b[8]&7)==fans[fan]);
        assert(((b[8]>>3)&7)==(swing?7:0));
        assert((b[8]&0xc0)==0 && b[12]==0);
        unsigned sum=0; for(int i=0;i<13;i++)sum+=b[i]; assert((sum&255)==b[13]);
        assert(ir_tcl_waveform(b,d)==227);
        assert(d[0]==3000 && d[1]==1650 && d[226]==500);
        for(int i=0;i<112;i++) {
            assert(d[2+2*i]==500);
            assert(d[3+2*i]==((b[i/8]>>(i%8)&1)?1050:325));
        }
        cases++;
    }
    s=(ir_ac_state_t){1,15,3,0,0};assert(!ir_tcl_valid(&s));
    s.temperature=32;assert(!ir_tcl_valid(&s));s.temperature=24;
    s.mode=0;assert(!ir_tcl_valid(&s));s.mode=3;s.fan=4;assert(!ir_tcl_valid(&s));
    s.fan=0;s.swing=2;assert(!ir_tcl_valid(&s));s.swing=0;s.power=2;assert(!ir_tcl_valid(&s));
    printf("PASS: %u TCL112AC states, known vector, LSB waveform and invalid settings\n",cases);
    return 0;
}
