#include "main.h"
#include "bsp_lvgl.h"
#include "bsp_lcd_display.h"
#include "bsp_lcd_draw.h"
#include "bsp_lcd_touch.h"
#include "bsp_sdram.h"
#include "lvgl.h"
#include "ui.h"

#define LVGL_HOR_RES            800U
#define LVGL_VER_RES            480U
#define LVGL_DRAW_BUF_LINES     40U
#define LVGL_DRAW_BUF_BYTES     (LVGL_HOR_RES * LVGL_DRAW_BUF_LINES * 2U)
/* Framebuffer occupies SDRAM_BANK_ADDR .. +0xBB800; draw buffers follow. */
#define LVGL_DRAW_BUF1_ADDR     (SDRAM_BANK_ADDR + 0x000C0000UL)
#define LVGL_DRAW_BUF2_ADDR     (SDRAM_BANK_ADDR + 0x000D0000UL)

static uint8_t lvgl_touch_ready;

static void lvgl_flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    if (area->x2 >= area->x1 && area->y2 >= area->y1)
    {
        LCD_DrawFilledRect((uint16_t)area->x1, (uint16_t)area->y1,
                           (uint16_t)area->x2, (uint16_t)area->y2, px_map);
    }
    lv_display_flush_ready(disp);
}

static void lvgl_touch_read_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    Touch_Point_t points[10];
    int8_t num = 0;

    (void)indev;

    if (lvgl_touch_ready && LCD_Touch_Get_Points_Data(points, &num) == 0 && num > 0)
    {
        int32_t raw_x = (int32_t)points[0].x;
        int32_t raw_y = (int32_t)points[0].y;
        if (raw_x < 0) raw_x = 0;
        if (raw_x >= (int32_t)LVGL_HOR_RES) raw_x = (int32_t)LVGL_HOR_RES - 1;
        if (raw_y < 0) raw_y = 0;
        if (raw_y >= (int32_t)LVGL_VER_RES) raw_y = (int32_t)LVGL_VER_RES - 1;
        /* GT9157 on this V1 panel reports X mirrored relative to the LCD. */
        data->point.x = (int32_t)LVGL_HOR_RES - 1 - raw_x;
        data->point.y = raw_y;
        data->state = LV_INDEV_STATE_PRESSED;
    }
    else
    {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

void BSP_LVGL_Init(uint8_t touch_ready)
{
    lvgl_touch_ready = touch_ready;

    lv_init();
    lv_tick_set_cb(HAL_GetTick);

    lv_display_t *disp = lv_display_create((int32_t)LVGL_HOR_RES, (int32_t)LVGL_VER_RES);
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(disp, (void *)LVGL_DRAW_BUF1_ADDR, (void *)LVGL_DRAW_BUF2_ADDR,
                           LVGL_DRAW_BUF_BYTES, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(disp, lvgl_flush_cb);

    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, lvgl_touch_read_cb);

    UI_Init();
}

void BSP_LVGL_Handler(void)
{
    lv_timer_handler();
}
