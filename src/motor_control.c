#include "motor_control.h"
#include "app_config.h"

void motor_init(void)
{
    motor_stop();
}

void motor_start(void)
{
    R_IOPORT_PinWrite(&g_ioport_ctrl, MOTOR_RELAY_PIN, MOTOR_ON_LEVEL);
}

void motor_stop(void)
{
    R_IOPORT_PinWrite(&g_ioport_ctrl, MOTOR_RELAY_PIN, MOTOR_OFF_LEVEL);
}

void motor_toggle_test(void)
{
    motor_start();
    R_BSP_SoftwareDelay(TEST_DELAY_MS, BSP_DELAY_UNITS_MILLISECONDS);

    motor_stop();
    R_BSP_SoftwareDelay(TEST_DELAY_MS, BSP_DELAY_UNITS_MILLISECONDS);
}
