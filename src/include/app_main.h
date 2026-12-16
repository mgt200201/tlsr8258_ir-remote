#pragma once

typedef enum {
    APP_IR_OFF,
    APP_IR_ON,
    APP_IR_TOGGLE,
} app_ir_command_t;

void app_ir_command(app_ir_command_t command);
void app_refresh_led(void);
void app_schedule_battery_report(void);
