/* TCL112AC reference: IRremoteESP8266 ir_Tcl.h/.cpp, David Conran.
 * See THIRD_PARTY_NOTICES.md. Portable byte masks avoid C bitfield ABI issues. */
#include "ir_tcl.h"
#include <string.h>
int ir_tcl_valid(const ir_ac_state_t *s)
{
    return s->power <= 1 && s->temperature >= 16 && s->temperature <= 31 &&
        (s->mode == 1 || s->mode == 2 || s->mode == 3 || s->mode == 7 || s->mode == 8) &&
        (s->fan <= 3 || s->fan == 5) && s->swing <= 1;
}
void ir_tcl_encode(const ir_ac_state_t *s, uint8_t b[14])
{
    static const uint8_t base[14] = {0x23,0xcb,0x26,1,0,0x20,3,7,0x40,0,0,0,0x80,0};
    memcpy(b, base, 14);
    b[5] |= s->power << 2; b[6] = s->mode; b[7] = 31-s->temperature;
    b[8] = 0x40 | s->fan | (s->swing ? 0x38 : 0);
    b[13] = 0;
    for (uint8_t i = 0; i < 13; i++) b[13] += b[i];
}
uint16_t ir_tcl_waveform(const uint8_t b[14], uint16_t d[227])
{
    uint16_t n = 0;
    d[n++] = 3000; d[n++] = 1650;
    for (uint8_t i = 0; i < 14; i++)
        for (uint8_t bit = 0; bit < 8; bit++) {
            d[n++] = 500; d[n++] = (b[i] & (1u << bit)) ? 1050 : 325;
        }
    d[n++] = 500;
    return n;
}
