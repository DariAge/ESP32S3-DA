/*
 * ui_screen_control.c
 *
 *  Created on: 20 dic. 2026
 *      Author: DaroA
 */

#include "ui_screen_control.h"
#include "ui_screen_status.h"
#include "esp_log.h"
#include <stdio.h>

static const char *TAG = "UI_CTRL";

static lv_obj_t *s_gauge_arc   = NULL;
static lv_obj_t *s_gauge_label = NULL;
static lv_obj_t *s_slider      = NULL;
static lv_obj_t *s_btn_run     = NULL;
static lv_obj_t *s_btn_label   = NULL;
static bool      s_is_running  = false;

static void slider_event_cb(lv_event_t *e)
{
    lv_obj_t *slider = lv_event_get_target(e);
    int32_t val = lv_slider_get_value(slider);

    lv_arc_set_value(s_gauge_arc, val);
    lv_label_set_text_fmt(s_gauge_label, "%d%%", (int)val);

    // Sincroniza también el monitor de la Pestaña 2
    ui_screen_status_update_setpoint((uint8_t)val);

    // Al soltar el dedo, acá despacharás "$CMD:WR,1,<val>#" por UART2
    if (lv_event_get_code(e) == LV_EVENT_RELEASED) {
        ESP_LOGI(TAG, "Nuevo Setpoint confirmado: %d%%", (int)val);
    }
}

static void btn_run_event_cb(lv_event_t *e)
{
    (void)e;
    s_is_running = !s_is_running;

    if (s_is_running) {
        lv_label_set_text(s_btn_label, "DETENER (STOP)");
        lv_obj_set_style_bg_color(s_btn_run, lv_color_hex(0xC53030), 0); // Rojo
        lv_obj_set_style_arc_color(s_gauge_arc, lv_color_hex(0x38A169), LV_PART_INDICATOR);
    } else {
        lv_label_set_text(s_btn_label, "ARRANCAR (RUN)");
        lv_obj_set_style_bg_color(s_btn_run, lv_color_hex(0x2F855A), 0); // Verde
        lv_obj_set_style_arc_color(s_gauge_arc, lv_color_hex(0x3182CE), LV_PART_INDICATOR);
    }

    ui_screen_status_update_run_state(s_is_running);
    ESP_LOGI(TAG, "Estado botón: %s", s_is_running ? "RUN" : "STOP");
}

void ui_screen_control_create(lv_obj_t *parent)
{
    // --- Columna Izquierda: Gauge Circular (Arco) ---
    s_gauge_arc = lv_arc_create(parent);
    lv_obj_set_size(s_gauge_arc, 260, 260);
    lv_obj_align(s_gauge_arc, LV_ALIGN_LEFT_MID, 60, 0);
    lv_arc_set_rotation(s_gauge_arc, 135);
    lv_arc_set_bg_angles(s_gauge_arc, 0, 270);
    lv_arc_set_range(s_gauge_arc, 0, 100);
    lv_arc_set_value(s_gauge_arc, 50);
    lv_obj_remove_style(s_gauge_arc, NULL, LV_PART_KNOB);   // Solo lectura (sin perilla)
    lv_obj_clear_flag(s_gauge_arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_width(s_gauge_arc, 24, LV_PART_MAIN);
    lv_obj_set_style_arc_width(s_gauge_arc, 24, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(s_gauge_arc, lv_color_hex(0x2D3748), LV_PART_MAIN);
    lv_obj_set_style_arc_color(s_gauge_arc, lv_color_hex(0x3182CE), LV_PART_INDICATOR);

    s_gauge_label = lv_label_create(s_gauge_arc);
    lv_label_set_text(s_gauge_label, "50%");
    lv_obj_set_style_text_font(s_gauge_label, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_color(s_gauge_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(s_gauge_label);

    lv_obj_t *lbl_unit = lv_label_create(s_gauge_arc);
    lv_label_set_text(lbl_unit, "POTENCIA");
    lv_obj_set_style_text_color(lbl_unit, lv_color_hex(0xA0AEC0), 0);
    lv_obj_align(lbl_unit, LV_ALIGN_BOTTOM_MID, 0, -25);

    // --- Columna Derecha: Slider + Botón RUN/STOP ---
    lv_obj_t *lbl_slider = lv_label_create(parent);
    lv_label_set_text(lbl_slider, "AJUSTE DE SETPOINT");
    lv_obj_set_style_text_font(lbl_slider, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(lbl_slider, lv_color_hex(0xE2E8F0), 0);
    lv_obj_align(lbl_slider, LV_ALIGN_TOP_RIGHT, -110, 65);

    s_slider = lv_slider_create(parent);
    lv_obj_set_size(s_slider, 320, 26);
    lv_obj_align(s_slider, LV_ALIGN_TOP_RIGHT, -60, 115);
    lv_slider_set_range(s_slider, 0, 100);
    lv_slider_set_value(s_slider, 50, LV_ANIM_OFF);
    lv_obj_add_event_cb(s_slider, slider_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(s_slider, slider_event_cb, LV_EVENT_RELEASED, NULL);

    // Botón principal de comando
    s_btn_run = lv_btn_create(parent);
    lv_obj_set_size(s_btn_run, 320, 85);
    lv_obj_align(s_btn_run, LV_ALIGN_BOTTOM_RIGHT, -60, -65);
    lv_obj_set_style_bg_color(s_btn_run, lv_color_hex(0x2F855A), 0);
    lv_obj_set_style_radius(s_btn_run, 12, 0);
    lv_obj_add_event_cb(s_btn_run, btn_run_event_cb, LV_EVENT_CLICKED, NULL);

    s_btn_label = lv_label_create(s_btn_run);
    lv_label_set_text(s_btn_label, "ARRANCAR (RUN)");
    lv_obj_set_style_text_font(s_btn_label, &lv_font_montserrat_20, 0);
    lv_obj_center(s_btn_label);
}

void ui_screen_control_set_power(uint8_t percent)
{
    if (percent > 100) percent = 100;
    if (s_gauge_arc && s_slider && s_gauge_label) {
        lv_arc_set_value(s_gauge_arc, percent);
        lv_slider_set_value(s_slider, percent, LV_ANIM_OFF);
        lv_label_set_text_fmt(s_gauge_label, "%u%%", percent);
    }
}


