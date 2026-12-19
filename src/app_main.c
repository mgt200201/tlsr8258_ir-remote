#include "tl_common.h"
#include "zb_api.h"
#include "app_main.h"
#include "hal/hal_button.h"
#include "hal/hal_led.h"
#include "svc/svc_pm.h"
#include "svc/svc_ir.h"
#include "zb/zb_cluster.h"
#include "zb/zb_network.h"

void app_ir_command(app_ir_command_t command)
{
    if (zb_network_is_resetting()) {
        return;
    }
    bool on = command == APP_IR_TOGGLE ? !svc_ir_target() : command == APP_IR_ON;
    if (!zb_network_ota_active()) { svc_ir_request(on); }
}

void app_refresh_led(void)
{
    if (!zb_network_is_resetting() && zb_network_ota_active()) {
        led_set_mode(LED_MODE_OTA);
        return;
    }
    switch (zb_network_state()) {
    case ZB_NETWORK_RESETTING:
        led_set_mode(LED_MODE_ON);
        break;
    case ZB_NETWORK_COMMISSIONING:
        led_set_mode(LED_MODE_SLOW);
        break;
    case ZB_NETWORK_REJOINING:
        led_set_mode(LED_MODE_FAST);
        break;
    default:
        led_set_mode(zb_cluster_is_identifying() ? LED_MODE_SLOW : LED_MODE_OFF);
        break;
    }
}

static void button_event(hal_button_event_t event)
{
    switch (event) {
    case HAL_BTN_EVENT_PRESS:
        if (zb_isDeviceJoinedNwk()) {
            zb_network_fast_poll();
        }
        break;
    case HAL_BTN_EVENT_SINGLE_CLICK:
        zb_cluster_send_identify();
        app_ir_command(APP_IR_TOGGLE);
        break;
    case HAL_BTN_EVENT_DOUBLE_CLICK:
        zb_network_request_join();
        break;
    case HAL_BTN_EVENT_LONG_PRESS:
        zb_network_factory_reset();
        break;
    default:
        break;
    }
}

static void app_task(void)
{
    hal_button_scan();
    if (zb_network_is_resetting()) {
        return;
    }

    if (svc_ir_poll()) {
        zb_cluster_set_position(svc_ir_position());
    }
    zb_cluster_poll();
    svc_pm_poll(svc_ir_busy() || hal_button_is_busy() || zb_network_keeps_awake());
}

void user_init(bool isRetention)
{
    svc_ir_init();
    led_init();
    svc_pm_init();
    if (isRetention) {
        mac_phyReconfig();
        return;
    }

    hal_button_init(button_event);
    zb_network_stack_init();
    svc_ir_restore();
    af_simple_descriptor_t *endpoint = zb_cluster_init(svc_ir_position());

    ev_on_poll(EV_POLL_IDLE, app_task);
    zb_network_start(endpoint);
}
