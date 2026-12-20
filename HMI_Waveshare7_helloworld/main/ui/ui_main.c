/*
 * ui_main.c
 *
 *  Created on: 20 dic. 2026
 *      Author: DaroA
 */

#include "ui_main.h"
#include "ui_screen_control.h"
#include "ui_screen_status.h" 

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/i2c.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_lcd_touch_gt911.h"
#include "esp_lvgl_port.h"
#include "esp_log.h"
#include "lvgl.h"

static const char *TAG = "UI_MAIN";

// === Resolución y reloj del panel 7" Rev1.2 (800x480) ===
#define LCD_H_RES           800
#define LCD_V_RES           480
#define LCD_PIXEL_CLK_HZ    (16 * 1000 * 1000)

// === Pines RGB565 Waveshare ESP32-S3-Touch-LCD-7 Rev1.2 ===
#define PIN_NUM_HSYNC       46
#define PIN_NUM_VSYNC       3
#define PIN_NUM_DE          5
#define PIN_NUM_PCLK        7

#define PIN_NUM_DATA0       14 // B3
#define PIN_NUM_DATA1       38 // B4
#define PIN_NUM_DATA2       18 // B5
#define PIN_NUM_DATA3       17 // B6
#define PIN_NUM_DATA4       10 // B7
#define PIN_NUM_DATA5       39 // G2
#define PIN_NUM_DATA6       0  // G3
#define PIN_NUM_DATA7       45 // G4
#define PIN_NUM_DATA8       48 // G5
#define PIN_NUM_DATA9       47 // G6
#define PIN_NUM_DATA10      21 // G7
#define PIN_NUM_DATA11      1  // R3
#define PIN_NUM_DATA12      2  // R4
#define PIN_NUM_DATA13      42 // R5
#define PIN_NUM_DATA14      41 // R6
#define PIN_NUM_DATA15      40 // R7

// === Bus I2C compartido (CH422G + GT911) ===
#define I2C_MASTER_PORT     I2C_NUM_0
#define I2C_MASTER_SDA_IO   8
#define I2C_MASTER_SCL_IO   9
#define I2C_MASTER_FREQ_HZ  400000
#define TP_IRQ_GPIO         4

// Direcciones I2C internas del expansor CH422G
#define CH422G_ADDR_MODE    0x24
#define CH422G_ADDR_OUT     0x38

static lv_disp_draw_buf_t s_disp_buf;
static lv_disp_drv_t      s_disp_drv;

static esp_err_t ch422g_write_byte(uint8_t addr, uint8_t data)
{
    return i2c_master_write_to_device(I2C_MASTER_PORT, addr, &data, 1, pdMS_TO_TICKS(100));
}

static esp_err_t hw_i2c_and_expander_init(void)
{
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
    };
    ESP_ERROR_CHECK(i2c_param_config(I2C_MASTER_PORT, &conf));
    ESP_ERROR_CHECK(i2c_driver_install(I2C_MASTER_PORT, conf.mode, 0, 0, 0));

    // 1. Configurar pines EXIO0..7 del CH422G como salidas
    ESP_ERROR_CHECK(ch422g_write_byte(CH422G_ADDR_MODE, 0x01));

    // 2. Secuencia de reset de LCD y GT911 (TP_IRQ = 0 selecciona dir. I2C 0x5D)
    gpio_config_t irq_cfg = {
        .pin_bit_mask = (1ULL << TP_IRQ_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
    };
    gpio_config(&irq_cfg);
    gpio_set_level(TP_IRQ_GPIO, 0);

    // Bits EXIO: bit1=TP_RST, bit2=DISP(Backlight), bit3=LCD_RST, bit4=SD_CS, bit5=USB_SEL(0=USB)
    ESP_ERROR_CHECK(ch422g_write_byte(CH422G_ADDR_OUT, 0x14)); // LCD_RST=0, TP_RST=0, DISP=1, SD_CS=1
    vTaskDelay(pdMS_TO_TICKS(20));
    ESP_ERROR_CHECK(ch422g_write_byte(CH422G_ADDR_OUT, 0x1C)); // LCD_RST=1, TP_RST=0, DISP=1, SD_CS=1
    vTaskDelay(pdMS_TO_TICKS(100));
    ESP_ERROR_CHECK(ch422g_write_byte(CH422G_ADDR_OUT, 0x1E)); // LCD_RST=1, TP_RST=1, DISP=1, SD_CS=1
    vTaskDelay(pdMS_TO_TICKS(100));

    // Liberar TP_IRQ como entrada
    gpio_set_direction(TP_IRQ_GPIO, GPIO_MODE_INPUT);

    ESP_LOGI(TAG, "CH422G inicializado: Backlight ON, GT911 en 0x5D, USB nativo activo.");
    return ESP_OK;
}

static esp_lcd_panel_handle_t hw_rgb_lcd_init(void)
{
    esp_lcd_panel_handle_t panel_handle = NULL;

    esp_lcd_rgb_panel_config_t panel_config = {
        .data_width = 16,
        .psram_trans_align = 64,
        .num_fbs = 1,
        .bounce_buffer_size_px = LCD_H_RES * 10, // Evita deriva/parpadeo por ancho de banda PSRAM
        .clk_src = LCD_CLK_SRC_DEFAULT,
        .disp_gpio_num = -1,
        .pclk_gpio_num = PIN_NUM_PCLK,
        .vsync_gpio_num = PIN_NUM_VSYNC,
        .hsync_gpio_num = PIN_NUM_HSYNC,
        .de_gpio_num = PIN_NUM_DE,
        .data_gpio_nums = {
            PIN_NUM_DATA0,  PIN_NUM_DATA1,  PIN_NUM_DATA2,  PIN_NUM_DATA3,
            PIN_NUM_DATA4,  PIN_NUM_DATA5,  PIN_NUM_DATA6,  PIN_NUM_DATA7,
            PIN_NUM_DATA8,  PIN_NUM_DATA9,  PIN_NUM_DATA10, PIN_NUM_DATA11,
            PIN_NUM_DATA12, PIN_NUM_DATA13, PIN_NUM_DATA14, PIN_NUM_DATA15,
        },
        .timings = {
            .pclk_hz = LCD_PIXEL_CLK_HZ,
            .h_res = LCD_H_RES,
            .v_res = LCD_V_RES,
            .hsync_pulse_width = 4,
            .hsync_back_porch = 8,
            .hsync_front_porch = 8,
            .vsync_pulse_width = 4,
            .vsync_back_porch = 8,
            .vsync_front_porch = 8,
            .flags.pclk_active_neg = 1,
        },
        .flags.fb_in_psram = 1,
    };

    ESP_ERROR_CHECK(esp_lcd_new_rgb_panel(&panel_config, &panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));

    return panel_handle;
}

static esp_lcd_touch_handle_t hw_touch_init(void)
{
    esp_lcd_panel_io_handle_t tp_io_handle = NULL;
    esp_lcd_panel_io_i2c_config_t tp_io_config = ESP_LCD_TOUCH_IO_I2C_GT911_CONFIG();
    tp_io_config.scl_speed_hz = 0; // Requerido al usar el driver legacy driver/i2c.h
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_i2c((esp_lcd_i2c_bus_handle_t)I2C_MASTER_PORT,
                                             &tp_io_config, &tp_io_handle));

    esp_lcd_touch_config_t tp_cfg = {
        .x_max = LCD_H_RES,
        .y_max = LCD_V_RES,
        .rst_gpio_num = -1, // Ya reseteado vía CH422G
        .int_gpio_num = -1, // Lectura gestionada por esp_lvgl_port
        .levels = { .reset = 0, .interrupt = 0 },
        .flags = { .swap_xy = 0, .mirror_x = 0, .mirror_y = 0 },
    };

    esp_lcd_touch_handle_t tp_handle = NULL;
    ESP_ERROR_CHECK(esp_lcd_touch_new_i2c_gt911(tp_io_handle, &tp_cfg, &tp_handle));
    return tp_handle;
}

static void ui_build_navigation(void)
{
    // Contenedor raíz con barra de pestañas superior de 60 px (cómoda al tacto)
    lv_obj_t *tabview = lv_tabview_create(lv_scr_act(), LV_DIR_TOP, 60);
    lv_obj_set_style_bg_color(tabview, lv_color_hex(0x12161F), 0);

    // Estilizar la barra de pestañas superior
    lv_obj_t *tab_btns = lv_tabview_get_tab_btns(tabview);
    lv_obj_set_style_bg_color(tab_btns, lv_color_hex(0x1E2533), 0);
    lv_obj_set_style_text_color(tab_btns, lv_color_hex(0x9AA5B8), 0);
    lv_obj_set_style_text_font(tab_btns, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(tab_btns, lv_color_hex(0xFFFFFF), LV_PART_ITEMS | LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(tab_btns, lv_color_hex(0x2B6CB0), LV_PART_ITEMS | LV_STATE_CHECKED);
    lv_obj_set_style_bg_opa(tab_btns, LV_OPA_COVER, LV_PART_ITEMS | LV_STATE_CHECKED);

    // Crear pestañas y delegar el contenido a cada archivo .c
    lv_obj_t *tab_control = lv_tabview_add_tab(tabview, "CONTROL");
    lv_obj_t *tab_status  = lv_tabview_add_tab(tabview, "ESTADO / RED");

    // Quitar scroll innecesario dentro de cada pestaña
    lv_obj_clear_flag(tab_control, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(tab_status, LV_OBJ_FLAG_SCROLLABLE);

    ui_screen_control_create(tab_control);
    ui_screen_status_create(tab_status);
}

static void rgb_flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_map)
{
    esp_lcd_panel_handle_t panel = (esp_lcd_panel_handle_t)drv->user_data;
    esp_lcd_panel_draw_bitmap(panel, area->x1, area->y1, area->x2 + 1, area->y2 + 1, color_map);
    lv_disp_flush_ready(drv);
}

esp_err_t ui_main_init(void)
{
    ESP_ERROR_CHECK(hw_i2c_and_expander_init());

    esp_lcd_panel_handle_t panel_handle = hw_rgb_lcd_init();
    esp_lcd_touch_handle_t touch_handle = hw_touch_init();

    // Inicializar tarea y mutex internos de LVGL
    const lvgl_port_cfg_t lvgl_cfg = ESP_LVGL_PORT_INIT_CONFIG();
    ESP_ERROR_CHECK(lvgl_port_init(&lvgl_cfg));
/*
    // Registrar pantalla RGB en LVGL
    const lvgl_port_display_cfg_t disp_cfg = {
        .panel_handle = panel_handle,
        .buffer_size = LCD_H_RES * 80,
        .double_buffer = true,
        .hres = LCD_H_RES,
        .vres = LCD_V_RES,
        .monochrome = false,
        .rotation = { .swap_xy = false, .mirror_x = false, .mirror_y = false },
        .flags = { .buff_dma = false, .buff_spiram = true },
    };
    const lvgl_port_display_rgb_cfg_t rgb_cfg = {
        .flags = { .bb_mode = false, .avoid_tearing = false },
    };
    lv_disp_t *disp = lvgl_port_add_disp_rgb(&disp_cfg, &rgb_cfg);
*/
	// Reemplazar el bloque disp_cfg / rgb_cfg / lvgl_port_add_disp_rgb() por esto:
    const size_t buf_px = LCD_H_RES * 80;
    lv_color_t *buf1 = heap_caps_malloc(buf_px * sizeof(lv_color_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    lv_color_t *buf2 = heap_caps_malloc(buf_px * sizeof(lv_color_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (buf1 == NULL || buf2 == NULL) {
        ESP_LOGE(TAG, "Sin memoria PSRAM para los buffers de LVGL.");
        return ESP_ERR_NO_MEM;
    }

    lv_disp_draw_buf_init(&s_disp_buf, buf1, buf2, buf_px);
    lv_disp_drv_init(&s_disp_drv);
    s_disp_drv.hor_res   = LCD_H_RES;
    s_disp_drv.ver_res   = LCD_V_RES;
    s_disp_drv.flush_cb  = rgb_flush_cb;
    s_disp_drv.draw_buf  = &s_disp_buf;
    s_disp_drv.user_data = panel_handle;

    lv_disp_t *disp = NULL;
    if (lvgl_port_lock(0)) {
        disp = lv_disp_drv_register(&s_disp_drv);
        lvgl_port_unlock();
    }
    if (disp == NULL) {
        ESP_LOGE(TAG, "Fallo al registrar el display RGB en LVGL.");
        return ESP_FAIL;
    }

    // Registrar táctil GT911 en LVGL
    const lvgl_port_touch_cfg_t touch_cfg = {
        .disp = disp,
        .handle = touch_handle,
    };
    lvgl_port_add_touch(&touch_cfg);

    // Construir pantallas bajo lock de LVGL (regla obligatoria con FreeRTOS)
    if (lvgl_port_lock(0)) {
        ui_build_navigation();
        lvgl_port_unlock();
    }

    ESP_LOGI(TAG, "Interfaz HMI inicializada con éxito.");
    return ESP_OK;
}


