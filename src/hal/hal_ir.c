#include "tl_common.h"
#include "hal_ir.h"
/* 254 words fit the SDK 511-byte DMA maximum. Carrier 8MHz/211,
 * duty 1/3. Shadow period 8 clocks makes spaces exact microseconds.
 * Register sequence follows the Telink PWM_IR_DMA_FIFO_MODE reference:
 * DMA feed alone starts the IR engine; pwm_start() is not used. */
static struct { u32 length; u16 wave[IR_MAX_SEGMENTS]; } __attribute__((aligned(4))) dma;
static bool active;
static u32 started, timeoutUs;
void ir_init(void)
{
    pwm_stop(PWM0_ID);
    reg_dma_chn_en &= ~FLD_DMA_CHN_PWM;
    pwm_ir_fifo_clr_data();
    pwm_clear_interrupt_status(PWM_IRQ_PWM0_IR_DMA_FIFO_DONE);
    gpio_write(IR_TX_PIN, 0);
    gpio_set_func(IR_TX_PIN, AS_GPIO);
    gpio_set_input_en(IR_TX_PIN, 0);
    gpio_set_output_en(IR_TX_PIN, 1);
    active = FALSE;
}
bool ir_send(const u16 *d, u16 count)
{
    if (active || !count || count > IR_MAX_SEGMENTS) return FALSE;
    u32 total = 0;
    for (u16 i = 0; i < count; i++) {
        u32 cycles = (i & 1) ? d[i] : ((u32)d[i]*8u+105u)/211u;
        if (!cycles || cycles > 0x3fff) return FALSE;
        dma.wave[i] = pwm_config_dma_fifo_waveform(!(i & 1),
            (i & 1) ? PWM0_PULSE_SHADOW : PWM0_PULSE_NORMAL, cycles);
        total += d[i];
    }
    if (total > 400000u) return FALSE;
    dma.length = count * sizeof(u16);
    pwm_set_clk(CLOCK_SYS_CLOCK_HZ, 8000000);
    gpio_set_func(IR_TX_PIN, AS_PWM0);
    pwm_set_mode(PWM0_ID, PWM_IR_DMA_FIFO_MODE);
    pwm_set_cycle_and_duty(PWM0_ID, 211, 70);
    pwm_set_pwm0_shadow_cycle_and_duty(8, 0);
    pwm_clear_interrupt_status(PWM_IRQ_PWM0_IR_DMA_FIFO_DONE);
    pwm_set_interrupt_disable(PWM_IRQ_PWM0_IR_DMA_FIFO_DONE);
    pwm_set_dma_address(&dma);
    started = clock_time(); timeoutUs = total+50000u; active = TRUE;
    pwm_start_dma_ir_sending();
    return TRUE;
}
bool ir_busy(void) { return active; }
s8 ir_poll(void)
{
    if (!active) return 0;
    if (pwm_get_interrupt_status(PWM_IRQ_PWM0_IR_DMA_FIFO_DONE)) { ir_init(); return 1; }
    if (clock_time_exceed(started, timeoutUs)) { ir_init(); return -1; }
    return 0;
}
