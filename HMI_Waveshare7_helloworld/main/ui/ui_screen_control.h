/*
 * ui_screen_control.h
 *
 *  Created on: 20 dic. 2026
 *      Author: DaroA
 */

#ifndef MAIN_UI_UI_SCREEN_CONTROL_H_
#define MAIN_UI_UI_SCREEN_CONTROL_H_

#include "lvgl.h"
#include <stdint.h>

void ui_screen_control_create(lv_obj_t *parent);

// Setter listo para ser llamado desde la tarea UART cuando el PLC cambie el valor
void ui_screen_control_set_power(uint8_t percent);

#endif /* MAIN_UI_UI_SCREEN_CONTROL_H_ */
