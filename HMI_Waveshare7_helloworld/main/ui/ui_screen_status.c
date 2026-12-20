/*
 * ui_screen_status.c
 *
 *  Created on: 20 dic. 2026
 *      Author: DaroA
 */

#include "ui_screen_status.h"
#include "ui_screen_control.h"
#include "esp_log.h"

static const char *TAG = "UI_STATUS";

static lv_obj_t *s_lbl_state    = NULL;
static lv_obj_t *s_lbl_setpoint = NULL;
static lv_obj_t *s_lbl_link     = NULL;

static void btn_reset_cb(lv_event_t *e)
{
    (void)e;
    // Demostración de comunicación inversa: Pestaña 2 actualiza Pestaña 1
    ui_screen_control_set_power(0);
    ui_screen_status_update_setpoint(0);
    ESP_LOGI(TAG, "Reset de setpoint a 0%% disparado desde Pestaña 2.");
}

static lv_obj_t *create_card(lv_obj_t *parent, const char *title, int x_ofs, int y_ofs, int w, int h)
{
    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_set_size(card, w, h);
    lv_obj_align(card, LV_ALIGN_TOP_LEFT, x_ofs, y_ofs);
    lv_obj_set_style_bg_color(card, lv_color_hex(0x1E2533), 0);
    lv_obj_set_style_border_color(card, lv_color_hex(0x2D3748), 0);
    lv_obj_set_style_radius(card, 12, 0);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *lbl_title = lv_label_create(card);
    lv_label_set_text(lbl_title, title);
    lv_obj_set_style_text_color(lbl_title, lv_color_hex(0xA0AEC0), 0);
    lv_obj_align(lbl_title, LV_ALIGN_TOP_LEFT, 0, 0);

    return card;
}

void ui_screen_status_create(lv_obj_t *parent)
{
    // Tarjeta 1: Estado de máquina
    lv_obj_t *card_state = create_card(parent, "ESTADO DE MAQUINA", 30, 30, 340, 140);
    s_lbl_state = lv_label_create(card_state);
    lv_label_set_text(s_lbl_state, "DETENIDO");
    lv_obj_set_style_text_font(s_lbl_state, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(s_lbl_state, lv_color_hex(0xECC94B), 0);
    lv_obj_align(s_lbl_state, LV_ALIGN_BOTTOM_LEFT, 0, -5);

    // Tarjeta 2: Setpoint actual
    lv_obj_t *card_sp = create_card(parent, "SETPOINT ACTUAL", 400, 30, 340, 140);
    s_lbl_setpoint = lv_label_create(card_sp);
    lv_label_set_text(s_lbl_setpoint, "50 %");
    lv_obj_set_style_text_font(s_lbl_setpoint, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(s_lbl_setpoint, lv_color_hex(0x63B3ED), 0);
    lv_obj_align(s_lbl_setpoint, LV_ALIGN_BOTTOM_LEFT, 0, -5);

    // Tarjeta 3: Enlace Gateway WROOM-32 / Modbus TCP
    lv_obj_t *card_net = create_card(parent, "ENLACE GATEWAY (UART2 / W5500)", 30, 200, 480, 140);
    s_lbl_link = lv_label_create(card_net);
    lv_label_set_text(s_lbl_link, "MODO DEMO LOCAL (SIN UART)");
    lv_obj_set_style_text_font(s_lbl_link, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(s_lbl_link, lv_color_hex(0xCBD5E0), 0);
    lv_obj_align(s_lbl_link, LV_ALIGN_BOTTOM_LEFT, 0, -10);

    // Botón de acción rápida (poner potencia en 0%)
    lv_obj_t *btn_reset = lv_btn_create(parent);
    lv_obj_set_size(btn_reset, 200, 140);
    lv_obj_align(btn_reset, LV_ALIGN_TOP_LEFT, 540, 200);
    lv_obj_set_style_bg_color(btn_reset, lv_color_hex(0x4A5568), 0);
    lv_obj_set_style_radius(btn_reset, 12, 0);
    lv_obj_add_event_cb(btn_reset, btn_reset_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *lbl_rst = lv_label_create(btn_reset);
    lv_label_set_text(lbl_rst, "RESET\nPOTENCIA");
    lv_obj_set_style_text_align(lbl_rst, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(lbl_rst, &lv_font_montserrat_20, 0);
    lv_obj_center(lbl_rst);
}

void ui_screen_status_update_run_state(bool running)
{
    if (!s_lbl_state) return;
    lv_label_set_text(s_lbl_state, running ? "EN MARCHA (RUN)" : "DETENIDO");
    lv_obj_set_style_text_color(s_lbl_state,
                                running ? lv_color_hex(0x48BB78) : lv_color_hex(0xECC94B), 0);
}

void ui_screen_status_update_setpoint(uint8_t percent)
{
    if (!s_lbl_setpoint) return;
    lv_label_set_text_fmt(s_lbl_setpoint, "%u %%", percent);
}


