/*
 * ui_main.h
 *
 *  Created on: 19 dic. 2026
 *      Author: DaroA
 */

#ifndef MAIN_UI_UI_MAIN_H_
#define MAIN_UI_UI_MAIN_H_

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Inicializa I2C, expansor CH422G, LCD RGB 800x480, táctil GT911,
 *        motor LVGL y construye la barra superior de pestañas con las pantallas.
 */
esp_err_t ui_main_init(void);

#ifdef __cplusplus
}
#endif // UI_MAIN_H

#endif /* MAIN_UI_UI_MAIN_H_ */
