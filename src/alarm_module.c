#include "alarm_module.h"
#include "app_config.h"

void alarm_init(void)
{
    alarm_off();
}

void alarm_on(void)
{
    R_IOPORT_PinWrite(&g_ioport_ctrl, ALARM_PIN, ALARM_ON_LEVEL);
}

void alarm_off(void)
{
    R_IOPORT_PinWrite(&g_ioport_ctrl, ALARM_PIN, ALARM_OFF_LEVEL);
}

void alarm_toggle_test(void)
{
    alarm_on();
    R_BSP_SoftwareDelay(TEST_DELAY_MS, BSP_DELAY_UNITS_MILLISECONDS);

    alarm_off();
    R_BSP_SoftwareDelay(TEST_DELAY_MS, BSP_DELAY_UNITS_MILLISECONDS);
}
