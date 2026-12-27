#include "ui.h"
#include "lvgl.h"

#define UI_COLOR_BG       lv_color_hex(0x0F172A)
#define UI_COLOR_CARD     lv_color_hex(0x1E293B)
#define UI_COLOR_TEXT     lv_color_hex(0xE2E8F0)
#define UI_COLOR_MUTED    lv_color_hex(0x94A3B8)
#define UI_COLOR_ACCENT   lv_color_hex(0x3B82F6)
#define UI_COLOR_LED_OFF  lv_color_hex(0x334155)
#define UI_COLOR_LED_ON   lv_color_hex(0xF97316)

static lv_obj_t *led_indicator;
static lv_obj_t *led_label;
static lv_obj_t *touch_label;
static UI_LedToggleCb_t led_toggle_cb;
static uint8_t led_on;

static void update_led_ui(void)
{
    lv_obj_set_style_bg_color(led_indicator, led_on ? UI_COLOR_LED_ON : UI_COLOR_LED_OFF, 0);
    lv_label_set_text(led_label, led_on ? "RED LED: ON" : "RED LED: OFF");
    lv_obj_set_style_text_color(led_label, led_on ? UI_COLOR_LED_ON : UI_COLOR_MUTED, 0);
}

void UI_SetLedState(uint8_t on)
{
    led_on = on ? 1 : 0;
    if (led_label != NULL)
    {
        update_led_ui();
    }
}

void UI_SetLedToggleCallback(UI_LedToggleCb_t cb)
{
    led_toggle_cb = cb;
}

static void led_button_cb(lv_event_t *e)
{
    (void)e;
    if (led_toggle_cb != NULL)
    {
        led_toggle_cb();
    }
    else
    {
        UI_SetLedState(!led_on);
    }
}

static void screen_touch_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST)
    {
        lv_label_set_text(touch_label, "Touch: released");
        return;
    }

    if (code == LV_EVENT_PRESSED || code == LV_EVENT_PRESSING)
    {
        lv_indev_t *indev = lv_indev_active();
        lv_point_t p;

        if (indev != NULL)
        {
            lv_indev_get_point(indev, &p);
            lv_label_set_text_fmt(touch_label, "Touch: x=%d y=%d", (int)p.x, (int)p.y);
        }
    }
}

void UI_Init(void)
{
    lv_obj_t *scr = lv_screen_active();
    lv_obj_clean(scr);
    lv_obj_set_scrollable(scr, false);
    lv_obj_set_clickable(scr, true);
    lv_obj_set_style_bg_color(scr, UI_COLOR_BG, 0);
    lv_obj_add_event_cb(scr, screen_touch_cb, LV_EVENT_ALL, NULL);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "STM32F429 V1 | LVGL 9.6.1");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(title, UI_COLOR_TEXT, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 24);

    lv_obj_t *card = lv_obj_create(scr);
    lv_obj_set_size(card, 560, 300);
    lv_obj_align(card, LV_ALIGN_TOP_MID, 0, 90);
    lv_obj_set_style_bg_color(card, UI_COLOR_CARD, 0);
    lv_obj_set_style_border_width(card, 0, 0);
    lv_obj_set_style_radius(card, 16, 0);
    lv_obj_set_style_pad_all(card, 24, 0);
    lv_obj_set_style_pad_gap(card, 18, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_scrollable(card, false);

    led_indicator = lv_obj_create(card);
    lv_obj_set_size(led_indicator, 76, 76);
    lv_obj_set_style_radius(led_indicator, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(led_indicator, 0, 0);
    lv_obj_set_scrollable(led_indicator, false);

    led_label = lv_label_create(card);
    lv_obj_set_style_text_font(led_label, &lv_font_montserrat_24, 0);

    lv_obj_t *btn = lv_button_create(card);
    lv_obj_set_size(btn, 320, 68);
    lv_obj_set_style_bg_color(btn, UI_COLOR_ACCENT, 0);
    lv_obj_add_event_cb(btn, led_button_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *btn_label = lv_label_create(btn);
    lv_label_set_text(btn_label, "Toggle RED LED");
    lv_obj_set_style_text_font(btn_label, &lv_font_montserrat_16, 0);
    lv_obj_center(btn_label);

    touch_label = lv_label_create(scr);
    lv_label_set_text(touch_label, "Touch: released");
    lv_obj_set_style_text_font(touch_label, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(touch_label, UI_COLOR_MUTED, 0);
    lv_obj_align(touch_label, LV_ALIGN_BOTTOM_MID, 0, -20);

    update_led_ui();
}
