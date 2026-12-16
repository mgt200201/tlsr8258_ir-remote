#pragma once
#include "types.h"
#include <stddef.h>
#include <string.h>
#define IR_MAX_SEGMENTS 254
#define IR_TX_PIN 2
#define PWM0_ID 0
#define FLD_DMA_CHN_PWM 128
#define PWM_IRQ_PWM0_IR_DMA_FIFO_DONE 2
#define PWM0_PULSE_SHADOW 16384
#define PWM0_PULSE_NORMAL 0
#define PWM_IR_DMA_FIFO_MODE 15
#define CLOCK_SYS_CLOCK_HZ 48000000
#define AS_GPIO 0
#define AS_PWM0 1
#define NV_MODULE_APP 1
#define NV_SUCC 0
extern u8 reg_dma_chn_en, irqStatus;
extern u32 now;
extern int output, mux, starts, stops, writes, nvFailure;
extern void *dmaAddress;
extern u16 period, duty, shadowPeriod;
static inline u32 clock_time(void) { return now; }
static inline bool clock_time_exceed(u32 t,u32 us) { return (u32)(now-t)>us; }
static inline void pwm_stop(int a) { (void)a; stops++; }
static inline void pwm_ir_fifo_clr_data(void) {}
static inline void pwm_clear_interrupt_status(int a) { irqStatus &= ~a; }
static inline void gpio_write(int a,int b) { (void)a; output=b; }
static inline void gpio_set_func(int a,int b) { (void)a; mux=b; }
static inline void gpio_set_input_en(int a,int b) { (void)a;(void)b; }
static inline void gpio_set_output_en(int a,int b) { (void)a;(void)b; }
static inline u16 pwm_config_dma_fifo_waveform(int a,int b,u16 c) { return (a<<15)|b|c; }
static inline void pwm_set_clk(int a,int b) { (void)a;(void)b; }
static inline void pwm_set_mode(int a,int b) { (void)a;(void)b; }
static inline void pwm_set_cycle_and_duty(int a,u16 b,u16 c) { (void)a;period=b;duty=c; }
static inline void pwm_set_pwm0_shadow_cycle_and_duty(u16 a,u16 b) { (void)b;shadowPeriod=a; }
static inline void pwm_set_interrupt_disable(int a) { (void)a; }
static inline void pwm_set_dma_address(void *p) { dmaAddress=p; }
static inline void pwm_start_dma_ir_sending(void) { starts++; }
static inline void pwm_start(int a) { (void)a; }
static inline int pwm_get_interrupt_status(int a) { return irqStatus&a; }
typedef struct { int32_t (*callback)(void *); } ev_timer_event_t;
extern ev_timer_event_t timer;
ev_timer_event_t *schedule(int32_t (*fn)(void *),void *arg,u32 ms);
#define TL_ZB_TIMER_SCHEDULE(fn,arg,ms) schedule(fn,arg,ms)
int nv_flashReadNew(int,int,int,int,u8 *);
int nv_flashWriteNew(int,int,int,int,u8 *);
