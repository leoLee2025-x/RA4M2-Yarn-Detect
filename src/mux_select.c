#include "mux_select.h"
#include "app_config.h"
#include "hal_data.h"

/*
 * 初始化多路复用器
 * 默认选择 CH0
 */
void mux_select_init(void)
{
    mux_select_channel(0);
}

/*
 * 4051 / 74HC4051 通道选择：
 *
 * CH0 -> S2 S1 S0 = 0 0 0
 * CH1 -> S2 S1 S0 = 0 0 1
 * CH2 -> S2 S1 S0 = 0 1 0
 * CH3 -> S2 S1 S0 = 0 1 1
 * CH4 -> S2 S1 S0 = 1 0 0
 * CH5 -> S2 S1 S0 = 1 0 1
 * CH6 -> S2 S1 S0 = 1 1 0
 * CH7 -> S2 S1 S0 = 1 1 1
 */
void mux_select_channel(uint8_t channel)
{
    channel = channel & 0x07U;

    bsp_io_level_t s0_level = (channel & 0x01U) ? BSP_IO_LEVEL_HIGH : BSP_IO_LEVEL_LOW;
    bsp_io_level_t s1_level = (channel & 0x02U) ? BSP_IO_LEVEL_HIGH : BSP_IO_LEVEL_LOW;
    bsp_io_level_t s2_level = (channel & 0x04U) ? BSP_IO_LEVEL_HIGH : BSP_IO_LEVEL_LOW;

    R_IOPORT_PinWrite(&g_ioport_ctrl, MUX_S0_PIN, s0_level);
    R_IOPORT_PinWrite(&g_ioport_ctrl, MUX_S1_PIN, s1_level);
    R_IOPORT_PinWrite(&g_ioport_ctrl, MUX_S2_PIN, s2_level);

    R_BSP_SoftwareDelay(MUX_SWITCH_DELAY_MS, BSP_DELAY_UNITS_MILLISECONDS);
}
