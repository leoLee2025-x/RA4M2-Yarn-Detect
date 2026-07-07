#include "oled_display.h"
#include "oled.h"

#include <stdint.h>

static void make_mask_line(char * line, const char * prefix, uint8_t mask)
{
    line[0] = prefix[0];
    line[1] = prefix[1];
    line[2] = ':';

    for (uint8_t i = 0; i < 8; i++)
    {
        if (mask & (1U << i))
        {
            line[3U + i] = (char)('0' + i);
        }
        else
        {
            line[3U + i] = '-';
        }
    }

    line[11] = '\0';
}

void oled_display_init(void)
{
    OLED_Init();
    OLED_Clear();
    OLED_ColorTurn(0);
    OLED_DisplayTurn(0);

    OLED_Clear();
    OLED_ShowString(0, 0,  (uint8_t *)"YARN DETECT", 16, 1);
    OLED_ShowString(0, 16, (uint8_t *)"OLED READY", 16, 1);
    OLED_Refresh();
}

void oled_display_update(uint8_t broken_mask, uint8_t blocked_mask)
{
    char broken_line[12];
    char blocked_line[12];

    make_mask_line(broken_line, "BR", broken_mask);
    make_mask_line(blocked_line, "BK", blocked_mask);

    OLED_Clear();

    OLED_ShowString(0, 0, (uint8_t *)"YARN DETECT", 16, 1);

    if ((broken_mask != 0U) && (blocked_mask != 0U))
    {
        OLED_ShowString(0, 16, (uint8_t *)"ALARM+BLOK", 16, 1);
    }
    else if (broken_mask != 0U)
    {
        OLED_ShowString(0, 16, (uint8_t *)"BROKEN", 16, 1);
    }
    else if (blocked_mask != 0U)
    {
        OLED_ShowString(0, 16, (uint8_t *)"BLOCKED", 16, 1);
    }
    else
    {
        OLED_ShowString(0, 16, (uint8_t *)"NORMAL", 16, 1);
    }

    OLED_ShowString(0, 32, (uint8_t *)broken_line, 16, 1);
    OLED_ShowString(0, 48, (uint8_t *)blocked_line, 16, 1);

    OLED_Refresh();
}
