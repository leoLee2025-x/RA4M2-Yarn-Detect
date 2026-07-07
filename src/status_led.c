#include "status_led.h"
#include "app_config.h"

void yellow_led_init(void)
{
    yellow_led_off();
}

void yellow_led_on(void)
{
    R_IOPORT_PinWrite(&g_ioport_ctrl, YELLOW_LED_PIN, YELLOW_LED_ON_LEVEL);
}

void yellow_led_off(void)
{
    R_IOPORT_PinWrite(&g_ioport_ctrl, YELLOW_LED_PIN, YELLOW_LED_OFF_LEVEL);
}

