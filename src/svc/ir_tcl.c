/* TCL 112-bit A/C protocol (TCL112AC family, domestic GYKQ-34/47 remotes).
 * Frame layout verified against real domestic TCL remote captures:
 *   23 CB 26 01 00 <0x24 on / 0x20 off> <mode> <31-temp> <fan | swingV<<3> 00 00 00 00 <sum>
 * Domestic captures keep byte 8 bit 6 and byte 12 bit 7 clear (export
 * TAC09CHSD remotes set them), so both bits stay 0 here. Portable byte masks
 * avoid C bitfield ABI issues. */
#include "ir_tcl.h"
#include <string.h>

#define TCL112_FRAME_LEN 14u

static bool tcl_valid(const ir_ac_state_t *s)
{
    return s->power <= 1 && s->temperature >= 16 && s->temperature <= 31 &&
        (s->mode == 1 || s->mode == 2 || s->mode == 3 || s->mode == 7 || s->mode == 8) &&
        (s->fan <= 3 || s->fan == 5) && s->swing <= 1;
}

static uint8_t tcl_encode(const ir_ac_state_t *s, uint8_t *b, uint8_t max_len)
{
    static const uint8_t base[TCL112_FRAME_LEN] = {0x23,0xcb,0x26,0x01,0x00,0x20,0x03,0x07,0x00,0x00,0x00,0x00,0x00,0x00};
    if (max_len < TCL112_FRAME_LEN) return 0;
    memcpy(b, base, TCL112_FRAME_LEN);
    b[5] |= s->power << 2; b[6] = s->mode; b[7] = 31-s->temperature;
    b[8] = s->fan | (s->swing ? 0x38 : 0);
    b[13] = 0;
    for (uint8_t i = 0; i < 13; i++) b[13] += b[i];
    return TCL112_FRAME_LEN;
}

static uint16_t tcl_waveform(const uint8_t *b, uint8_t len, uint16_t *d, uint16_t max_count)
{
    if (len != TCL112_FRAME_LEN) return 0;
    uint16_t needed = 2u + (uint16_t)len * 16u + 1u;
    if (max_count < needed) return 0;
    uint16_t n = 0;
    d[n++] = 3000; d[n++] = 1650;
    for (uint8_t i = 0; i < len; i++)
        for (uint8_t bit = 0; bit < 8; bit++) {
            d[n++] = 500; d[n++] = (b[i] & (1u << bit)) ? 1050 : 325;
        }
    d[n++] = 500;
    return n;
}

const ir_protocol_t ir_protocol_tcl = {
    "tcl112",
    tcl_valid,
    tcl_encode,
    tcl_waveform,
};
