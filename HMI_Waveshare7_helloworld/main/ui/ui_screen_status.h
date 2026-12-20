/*
 * ui_screen_status.h
 *
 *  Created on: 20 dic. 2026
 *      Author: DaroA
 */

#ifndef MAIN_UI_UI_SCREEN_STATUS_H_
#define MAIN_UI_UI_SCREEN_STATUS_H_

#include "lvgl.h"
#include <stdbool.h>
#include <stdint.h>

void ui_screen_status_create(lv_obj_t *parent);
void ui_screen_status_update_run_state(bool running);
void ui_screen_status_update_setpoint(uint8_t percent);


#endif /* MAIN_UI_UI_SCREEN_STATUS_H_ */
