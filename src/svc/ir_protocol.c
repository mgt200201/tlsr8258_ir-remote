/* A/C protocol driver registry.
 * To add a brand: implement ir_protocol_t in a new ir_xxx.c (see ir_tcl.c),
 * declare it extern here and add it with its ir_brand_t ID to brand_table
 * below. svc_ir/zb_cluster stay unchanged. Reserved brand IDs without a driver
 * are rejected when selecting the brand attribute. */
#include "ir_protocol.h"
#include "ir_tcl.h"

/* extern const ir_protocol_t ir_protocol_midea; */
/* extern const ir_protocol_t ir_protocol_gree; */

static const struct
{
    uint8_t brand;
    const ir_protocol_t *protocol;
} brand_table[] = {
    {IR_BRAND_TCL112, &ir_protocol_tcl},
    /* {IR_BRAND_MIDEA, &ir_protocol_midea}, */
    /* {IR_BRAND_GREE,  &ir_protocol_gree},  */
};

static uint8_t active_brand = IR_BRAND_TCL112;

const ir_protocol_t *ir_protocol_for_brand(uint8_t brand)
{
    for (uint8_t i = 0; i < sizeof(brand_table) / sizeof(brand_table[0]); i++) {
        if (brand_table[i].brand == brand) return brand_table[i].protocol;
    }
    return NULL;
}

const ir_protocol_t *ir_protocol_active(void)
{
    const ir_protocol_t *protocol = ir_protocol_for_brand(active_brand);
    return protocol ? protocol : ir_protocol_for_brand(IR_BRAND_TCL112);
}

uint8_t ir_protocol_active_brand(void)
{
    return active_brand;
}

bool ir_protocol_select_brand(uint8_t brand)
{
    if (!ir_protocol_for_brand(brand)) return FALSE;
    active_brand = brand;
    return TRUE;
}
