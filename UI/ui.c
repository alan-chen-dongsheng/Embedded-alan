#include "ui.h"
#include "lvgl.h"
#include <stdint.h>

#define UI_COLOR_BG         lv_color_hex(0x0F172A)
#define UI_COLOR_CARD       lv_color_hex(0x1E293B)
#define UI_COLOR_CARD_DARK  lv_color_hex(0x0B1220)
#define UI_COLOR_DIAL       lv_color_hex(0x111C33)
#define UI_COLOR_TEXT       lv_color_hex(0xF1F5F9)
#define UI_COLOR_MUTED      lv_color_hex(0x94A3B8)
#define UI_COLOR_ACCENT     lv_color_hex(0x3B82F6)
#define UI_COLOR_OFF        lv_color_hex(0x334155)

#define UI_COLOR_WEATHER    lv_color_hex(0x0EA5E9)
#define UI_COLOR_ALARM      lv_color_hex(0xF59E0B)
#define UI_COLOR_COUNTDOWN  lv_color_hex(0x10B981)

#define UI_COLOR_RED        lv_color_hex(0xEF4444)
#define UI_COLOR_GREEN      lv_color_hex(0x22C55E)
#define UI_COLOR_BLUE       lv_color_hex(0x3B82F6)

typedef enum {
    APP_WEATHER = 0,
    APP_ALARM,
    APP_COUNTDOWN,
    APP_COUNT
} ui_app_id_t;

typedef enum {
    PAGE_WATCH = 0,
    PAGE_APPS,
    PAGE_APP
} ui_page_t;

typedef struct {
    const char *name;
    const char *symbol;
    uint32_t color;
} ui_app_info_t;

static const ui_app_info_t app_info[APP_COUNT] = {
    {"Weather",   LV_SYMBOL_TINT, 0x0EA5E9},
    {"Alarm",     LV_SYMBOL_BELL, 0xF59E0B},
    {"Countdown", LV_SYMBOL_PLAY, 0x10B981},
};

static lv_obj_t *page_watch;
static lv_obj_t *page_apps;
static lv_obj_t *page_app;
static lv_obj_t *app_list;
static lv_obj_t *watch_time_label;
static lv_obj_t *watch_arc;
static lv_obj_t *app_page_icon;
static lv_obj_t *app_page_icon_label;
static lv_obj_t *app_page_title;
static lv_obj_t *app_page_subtitle;
static lv_obj_t *rgb_preview;
static lv_obj_t *rgb_preview_label;
static lv_obj_t *rgb_switches[3];
static lv_timer_t *watch_timer;

static ui_page_t current_page = PAGE_WATCH;
static uint8_t rgb_state[3];
static uint32_t watch_seconds = 10U * 3600U + 9U * 60U;

static const uint32_t rgb_colors[3] = {0xEF4444, 0x22C55E, 0x3B82F6};
static const char *rgb_names[3] = {"Red LED", "Green LED", "Blue LED"};

static UI_RgbLedCb_t rgb_led_cb;

static void update_rgb_preview(void);

void UI_SetLedState(uint8_t on)
{
    rgb_state[0] = on ? 1U : 0U;
    if(rgb_switches[0] != NULL) {
        if(rgb_state[0]) {
            lv_obj_add_state(rgb_switches[0], LV_STATE_CHECKED);
        }
        else {
            lv_obj_remove_state(rgb_switches[0], LV_STATE_CHECKED);
        }
    }
    update_rgb_preview();
}

void UI_SetRgbLedCallback(UI_RgbLedCb_t cb)
{
    rgb_led_cb = cb;
    if(rgb_led_cb != NULL) {
        rgb_led_cb(rgb_state[0], rgb_state[1], rgb_state[2]);
    }
}

static lv_obj_t *ui_create_page(lv_obj_t *parent)
{
    lv_obj_t *page = lv_obj_create(parent);
    lv_obj_remove_style_all(page);
    lv_obj_set_size(page, lv_pct(100), lv_pct(100));
    lv_obj_set_pos(page, 0, 0);
    lv_obj_set_scrollable(page, false);
    lv_obj_set_clickable(page, true);
    lv_obj_set_style_bg_opa(page, LV_OPA_TRANSP, 0);
    return page;
}

static lv_obj_t *ui_create_box(lv_obj_t *parent, lv_color_t color, int32_t radius)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_scrollable(obj, false);
    lv_obj_set_style_bg_color(obj, color, 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(obj, radius, 0);
    return obj;
}

static lv_obj_t *ui_create_circle(lv_obj_t *parent, int32_t diameter, lv_color_t color)
{
    lv_obj_t *circle = ui_create_box(parent, color, LV_RADIUS_CIRCLE);
    lv_obj_set_size(circle, diameter, diameter);
    lv_obj_set_clickable(circle, false);
    return circle;
}

static lv_obj_t *ui_create_label(lv_obj_t *parent, const char *text,
                                 const lv_font_t *font, lv_color_t color)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, color, 0);
    lv_obj_set_clickable(label, false);
    return label;
}

static void update_watch_time(void)
{
    uint32_t hour = (watch_seconds / 3600U) % 24U;
    uint32_t minute = (watch_seconds / 60U) % 60U;
    uint32_t second = watch_seconds % 60U;

    if(watch_time_label != NULL) {
        lv_label_set_text_fmt(watch_time_label, "%02d:%02d", (int)hour, (int)minute);
    }
    if(watch_arc != NULL) {
        lv_arc_set_value(watch_arc, (int32_t)second);
    }
}

static void watch_timer_cb(lv_timer_t *timer)
{
    (void)timer;
    watch_seconds = (watch_seconds + 1U) % 86400U;
    update_watch_time();
}

static void show_page(ui_page_t page)
{
    current_page = page;
    lv_obj_set_hidden(page_watch, page != PAGE_WATCH);
    lv_obj_set_hidden(page_apps, page != PAGE_APPS);
    lv_obj_set_hidden(page_app, page != PAGE_APP);

    if(page == PAGE_APPS && app_list != NULL) {
        lv_obj_scroll_to_y(app_list, 0, LV_ANIM_OFF);
    }
}

static void update_rgb_preview(void)
{
    uint8_t red = rgb_state[0];
    uint8_t green = rgb_state[1];
    uint8_t blue = rgb_state[2];
    uint8_t any_on = (red || green || blue) ? 1U : 0U;
    uint32_t color = ((red ? 0xFFUL : 0UL) << 16) |
                     ((green ? 0xFFUL : 0UL) << 8) |
                     (blue ? 0xFFUL : 0UL);

    if(rgb_led_cb != NULL) {
        rgb_led_cb(red, green, blue);
    }

    if(rgb_preview == NULL) {
        return;
    }

    lv_obj_set_style_bg_color(rgb_preview, any_on ? lv_color_hex(color) : UI_COLOR_OFF, 0);
    lv_label_set_text(rgb_preview_label, any_on ? "Light on" : "All off");
    lv_obj_set_style_text_color(rgb_preview_label, any_on ? UI_COLOR_TEXT : UI_COLOR_MUTED, 0);
}

static void open_app(ui_app_id_t app)
{
    const ui_app_info_t *info = &app_info[app];

    lv_obj_set_style_bg_color(app_page_icon, lv_color_hex(info->color), 0);
    lv_label_set_text(app_page_icon_label, info->symbol);
    lv_label_set_text(app_page_title, info->name);
    lv_label_set_text(app_page_subtitle, "Demo app - RGB control");

    for(int i = 0; i < 3; i++) {
        if(rgb_state[i]) {
            lv_obj_add_state(rgb_switches[i], LV_STATE_CHECKED);
        }
        else {
            lv_obj_remove_state(rgb_switches[i], LV_STATE_CHECKED);
        }
    }

    update_rgb_preview();
    show_page(PAGE_APP);
}

static void watch_click_cb(lv_event_t *e)
{
    (void)e;
    show_page(PAGE_APPS);
}

static void back_click_cb(lv_event_t *e)
{
    (void)e;
    show_page(PAGE_APPS);
}

static void app_row_click_cb(lv_event_t *e)
{
    ui_app_id_t app = (ui_app_id_t)(intptr_t)lv_event_get_user_data(e);
    open_app(app);
}

static void rgb_switch_cb(lv_event_t *e)
{
    lv_obj_t *sw = (lv_obj_t *)lv_event_get_target(e);
    int index = (int)(intptr_t)lv_event_get_user_data(e);

    if(lv_event_get_code(e) != LV_EVENT_VALUE_CHANGED || index < 0 || index >= 3) {
        return;
    }

    rgb_state[index] = lv_obj_has_state(sw, LV_STATE_CHECKED) ? 1U : 0U;
    update_rgb_preview();
}

static void screen_gesture_cb(lv_event_t *e)
{
    lv_indev_t *indev = lv_indev_active();
    lv_dir_t dir;

    if(lv_event_get_code(e) != LV_EVENT_GESTURE || indev == NULL) {
        return;
    }

    /* A swipe must not also count as a tap on the object under the finger. */
    lv_indev_wait_release(indev);

    dir = lv_indev_get_gesture_dir(indev);
    if(dir == LV_DIR_LEFT) {
        if(current_page == PAGE_APPS) {
            show_page(PAGE_WATCH);
        }
        else {
            show_page(PAGE_APPS);
        }
    }
    else if((dir == LV_DIR_RIGHT || dir == LV_DIR_TOP) && current_page == PAGE_WATCH) {
        show_page(PAGE_APPS);
    }
}

static void create_watch_page(lv_obj_t *parent)
{
    lv_obj_t *dial_bg;
    lv_obj_t *hint;

    page_watch = ui_create_page(parent);
    lv_obj_add_event_cb(page_watch, watch_click_cb, LV_EVENT_CLICKED, NULL);

    dial_bg = ui_create_circle(page_watch, 366, UI_COLOR_DIAL);
    lv_obj_center(dial_bg);

    watch_arc = lv_arc_create(page_watch);
    lv_obj_set_size(watch_arc, 420, 420);
    lv_obj_center(watch_arc);
    lv_arc_set_range(watch_arc, 0, 60);
    lv_obj_set_style_bg_opa(watch_arc, LV_OPA_TRANSP, 0);
    lv_obj_set_style_arc_width(watch_arc, 8, LV_PART_MAIN);
    lv_obj_set_style_arc_color(watch_arc, UI_COLOR_CARD, LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(watch_arc, true, LV_PART_MAIN);
    lv_obj_set_style_arc_width(watch_arc, 8, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(watch_arc, UI_COLOR_ACCENT, LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(watch_arc, true, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(watch_arc, LV_OPA_TRANSP, LV_PART_KNOB);
    lv_obj_set_style_border_width(watch_arc, 0, LV_PART_KNOB);
    lv_obj_set_clickable(watch_arc, false);
    lv_obj_set_scrollable(watch_arc, false);

    lv_obj_t *label_12 = ui_create_label(page_watch, "12", &lv_font_montserrat_16, UI_COLOR_MUTED);
    lv_obj_align(label_12, LV_ALIGN_CENTER, 0, -156);
    lv_obj_t *label_3 = ui_create_label(page_watch, "3", &lv_font_montserrat_16, UI_COLOR_MUTED);
    lv_obj_align(label_3, LV_ALIGN_CENTER, 156, 0);
    lv_obj_t *label_6 = ui_create_label(page_watch, "6", &lv_font_montserrat_16, UI_COLOR_MUTED);
    lv_obj_align(label_6, LV_ALIGN_CENTER, 0, 156);
    lv_obj_t *label_9 = ui_create_label(page_watch, "9", &lv_font_montserrat_16, UI_COLOR_MUTED);
    lv_obj_align(label_9, LV_ALIGN_CENTER, -156, 0);

    watch_time_label = ui_create_label(page_watch, "10:09", &lv_font_montserrat_48, UI_COLOR_TEXT);
    lv_obj_align(watch_time_label, LV_ALIGN_CENTER, 0, -24);

    lv_obj_t *date_label = ui_create_label(page_watch, "SAT, DEC 27", &lv_font_montserrat_16, UI_COLOR_MUTED);
    lv_obj_align(date_label, LV_ALIGN_CENTER, 0, 42);

    hint = ui_create_label(page_watch, "Tap or swipe left to open apps", &lv_font_montserrat_14, UI_COLOR_MUTED);
    lv_obj_align(hint, LV_ALIGN_BOTTOM_MID, 0, -16);
}

static void create_apps_page(lv_obj_t *parent)
{
    lv_obj_t *title;
    lv_obj_t *hint;

    page_apps = ui_create_page(parent);

    title = ui_create_label(page_apps, "Applications", &lv_font_montserrat_24, UI_COLOR_TEXT);
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 32, 22);

    hint = ui_create_label(page_apps, "Swipe left to exit", &lv_font_montserrat_14, UI_COLOR_MUTED);
    lv_obj_align(hint, LV_ALIGN_TOP_RIGHT, -32, 30);

    app_list = lv_obj_create(page_apps);
    lv_obj_remove_style_all(app_list);
    lv_obj_set_size(app_list, lv_pct(100), 402);
    lv_obj_align(app_list, LV_ALIGN_TOP_MID, 0, 78);
    lv_obj_set_style_pad_left(app_list, 32, 0);
    lv_obj_set_style_pad_right(app_list, 32, 0);
    lv_obj_set_style_pad_top(app_list, 12, 0);
    lv_obj_set_style_pad_bottom(app_list, 24, 0);
    lv_obj_set_style_pad_gap(app_list, 16, 0);
    lv_obj_set_flex_flow(app_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(app_list, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
    lv_obj_set_scrollable(app_list, true);
    lv_obj_set_scroll_dir(app_list, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(app_list, LV_SCROLLBAR_MODE_AUTO);
    lv_obj_set_style_bg_color(app_list, UI_COLOR_OFF, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(app_list, LV_OPA_COVER, LV_PART_SCROLLBAR);
    lv_obj_set_style_width(app_list, 6, LV_PART_SCROLLBAR);
    lv_obj_set_style_radius(app_list, LV_RADIUS_CIRCLE, LV_PART_SCROLLBAR);

    for(int i = 0; i < APP_COUNT; i++) {
        lv_obj_t *row = ui_create_box(app_list, UI_COLOR_CARD, 22);
        lv_obj_set_size(row, 736, 146);
        lv_obj_set_style_pad_left(row, 24, 0);
        lv_obj_set_style_pad_right(row, 24, 0);
        lv_obj_set_style_pad_gap(row, 22, 0);
        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_clickable(row, true);
        lv_obj_add_event_cb(row, app_row_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);

        lv_obj_t *icon = ui_create_circle(row, 86, lv_color_hex(app_info[i].color));
        lv_obj_t *symbol = ui_create_label(icon, app_info[i].symbol, &lv_font_montserrat_32, UI_COLOR_TEXT);
        lv_obj_center(symbol);

        lv_obj_t *name = ui_create_label(row, app_info[i].name, &lv_font_montserrat_24, UI_COLOR_TEXT);
        lv_obj_set_flex_grow(name, 1);

        lv_obj_t *arrow = ui_create_label(row, LV_SYMBOL_RIGHT, &lv_font_montserrat_16, UI_COLOR_MUTED);
        (void)arrow;
    }
}

static void create_app_page(lv_obj_t *parent)
{
    lv_obj_t *back_btn;
    lv_obj_t *back_label;
    lv_obj_t *back_hint;
    lv_obj_t *card;
    lv_obj_t *preview_col;
    lv_obj_t *preview_title;
    lv_obj_t *controls;

    page_app = ui_create_page(parent);

    back_btn = lv_button_create(page_app);
    lv_obj_set_size(back_btn, 112, 48);
    lv_obj_align(back_btn, LV_ALIGN_TOP_LEFT, 24, 20);
    lv_obj_set_style_bg_color(back_btn, UI_COLOR_CARD, 0);
    lv_obj_set_style_bg_color(back_btn, UI_COLOR_OFF, LV_STATE_PRESSED);
    lv_obj_set_style_radius(back_btn, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_shadow_width(back_btn, 0, 0);
    lv_obj_add_event_cb(back_btn, back_click_cb, LV_EVENT_CLICKED, NULL);
    back_label = ui_create_label(back_btn, LV_SYMBOL_LEFT " Back", &lv_font_montserrat_16, UI_COLOR_TEXT);
    lv_obj_center(back_label);

    app_page_icon = ui_create_circle(page_app, 64, UI_COLOR_ACCENT);
    lv_obj_align(app_page_icon, LV_ALIGN_TOP_LEFT, 158, 12);
    app_page_icon_label = ui_create_label(app_page_icon, LV_SYMBOL_TINT, &lv_font_montserrat_32, UI_COLOR_TEXT);
    lv_obj_center(app_page_icon_label);

    app_page_title = ui_create_label(page_app, "Weather", &lv_font_montserrat_24, UI_COLOR_TEXT);
    lv_obj_align(app_page_title, LV_ALIGN_TOP_LEFT, 236, 20);

    app_page_subtitle = ui_create_label(page_app, "Demo app - RGB control", &lv_font_montserrat_14, UI_COLOR_MUTED);
    lv_obj_align(app_page_subtitle, LV_ALIGN_TOP_LEFT, 236, 52);

    back_hint = ui_create_label(page_app, "Swipe left to go back", &lv_font_montserrat_14, UI_COLOR_MUTED);
    lv_obj_align(back_hint, LV_ALIGN_TOP_RIGHT, -28, 30);

    card = ui_create_box(page_app, UI_COLOR_CARD, 24);
    lv_obj_set_size(card, 720, 344);
    lv_obj_align(card, LV_ALIGN_TOP_MID, 0, 98);
    lv_obj_set_style_pad_all(card, 24, 0);
    lv_obj_set_style_pad_gap(card, 24, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    preview_col = lv_obj_create(card);
    lv_obj_remove_style_all(preview_col);
    lv_obj_set_size(preview_col, 190, lv_pct(100));
    lv_obj_set_scrollable(preview_col, false);
    lv_obj_set_clickable(preview_col, false);
    lv_obj_set_style_pad_gap(preview_col, 12, 0);
    lv_obj_set_flex_flow(preview_col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(preview_col, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    preview_title = ui_create_label(preview_col, "RGB LED", &lv_font_montserrat_14, UI_COLOR_MUTED);
    (void)preview_title;
    rgb_preview = ui_create_circle(preview_col, 112, UI_COLOR_OFF);
    rgb_preview_label = ui_create_label(preview_col, "All off", &lv_font_montserrat_16, UI_COLOR_MUTED);

    controls = lv_obj_create(card);
    lv_obj_remove_style_all(controls);
    lv_obj_set_height(controls, lv_pct(100));
    lv_obj_set_flex_grow(controls, 1);
    lv_obj_set_scrollable(controls, false);
    lv_obj_set_style_pad_gap(controls, 14, 0);
    lv_obj_set_flex_flow(controls, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(controls, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);

    for(int i = 0; i < 3; i++) {
        lv_obj_t *row = ui_create_box(controls, UI_COLOR_CARD_DARK, 18);
        lv_obj_set_size(row, lv_pct(100), 84);
        lv_obj_set_style_pad_left(row, 20, 0);
        lv_obj_set_style_pad_right(row, 20, 0);
        lv_obj_set_style_pad_gap(row, 14, 0);
        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_clickable(row, false);

        lv_obj_t *dot = ui_create_circle(row, 22, lv_color_hex(rgb_colors[i]));
        (void)dot;
        lv_obj_t *name = ui_create_label(row, rgb_names[i], &lv_font_montserrat_24, UI_COLOR_TEXT);
        lv_obj_set_flex_grow(name, 1);

        lv_obj_t *sw = lv_switch_create(row);
        lv_obj_set_size(sw, 84, 44);
        lv_obj_set_style_bg_color(sw, UI_COLOR_OFF, LV_PART_MAIN);
        lv_obj_set_style_bg_color(sw, lv_color_hex(rgb_colors[i]), LV_PART_INDICATOR);
        lv_obj_set_style_bg_color(sw, lv_color_white(), LV_PART_KNOB);
        lv_obj_add_event_cb(sw, rgb_switch_cb, LV_EVENT_VALUE_CHANGED, (void *)(intptr_t)i);
        rgb_switches[i] = sw;
    }
}

void UI_Init(void)
{
    lv_obj_t *scr = lv_screen_active();

    if(watch_timer != NULL) {
        lv_timer_delete(watch_timer);
        watch_timer = NULL;
    }

    lv_obj_clean(scr);
    lv_obj_set_scrollable(scr, false);
    lv_obj_set_style_bg_color(scr, UI_COLOR_BG, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_add_event_cb(scr, screen_gesture_cb, LV_EVENT_GESTURE, NULL);

    create_watch_page(scr);
    create_apps_page(scr);
    create_app_page(scr);

    update_watch_time();
    show_page(PAGE_WATCH);
    watch_timer = lv_timer_create(watch_timer_cb, 1000, NULL);
}
