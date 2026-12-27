#include "lvgl.h"
#include "ui.h"

#define SIM_HOR_RES 800
#define SIM_VER_RES 480

int main(void)
{
    lv_init();

    lv_display_t *disp = lv_sdl_window_create(SIM_HOR_RES, SIM_VER_RES);
    if (disp == NULL)
    {
        return 1;
    }
    lv_sdl_window_set_title(disp, "STM32F429 V1 - LVGL Simulator");
    lv_sdl_mouse_create();

    UI_Init();

    for (;;)
    {
        lv_timer_handler();
        lv_delay_ms(5);
    }
}
