# HMI Waveshare 7" Rev1.2 — Template Base (ESP-IDF v5.3.1 + LVGL v8.4)

Proyecto base de interfaz gráfica para la pantalla **Waveshare ESP32-S3-Touch-LCD-7 Rev1.2** (`800x480`, `ST7262`, expansor `CH422G`, táctil `GT911`).  
Incluye navegación modular mediante `lv_tabview` superior con dos pestañas (`CONTROL` y `ESTADO / RED`), *gauge* circular, *slider* y botón `RUN/STOP`.

---

## Estructura del proyecto

```text
├── CMakeLists.txt
├── sdkconfig.defaults        # Configuración base de Flash, PSRAM y fuentes LVGL
├── .gitignore
└── main/
    ├── CMakeLists.txt
    ├── idf_component.yml     # Dependencias gestionadas (LVGL, esp_lvgl_port, GT911)
    ├── main.c
    └── ui/
        ├── ui_main.h/.c          # Init de I2C, CH422G, RGB, GT911, LVGL y TabView
        ├── ui_screen_control.h/.c
        └── ui_screen_status.h/.c
```
## Configuraciones obligatorias

### 1. `main/idf_component.yml`
Descarga automáticamente LVGL v8.4, el port oficial de Espressif (maneja mutex, ticks y tarea LVGL por vos) y el driver táctil GT911. Crear el archivo dentro de `main/` y pegar:

```yaml
dependencies:
  idf: ">=5.1"
  lvgl/lvgl: "~8.4.0"
  espressif/esp_lvgl_port: "^2.3.0"
  espressif/esp_lcd_touch_gt911: "^1.1.0"
```

*(Esto es particular de cada proyecto, independientemente de haber trabajado con LVGL dentro de la misma carpeta.)*

### 2. `sdkconfig.defaults` (en la raíz del proyecto)
Configuración base de Flash, PSRAM Octal y fuentes LVGL. Abrir con editor de texto, pegar y guardar:

```ini
CONFIG_IDF_TARGET="esp32s3"
CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ_240=y
CONFIG_FREERTOS_HZ=1000

# Flash y PSRAM Octal obligatorias para Waveshare 7"
CONFIG_ESPTOOLPY_FLASHMODE_QIO=y
CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y
CONFIG_SPIRAM=y
CONFIG_SPIRAM_MODE_OCT=y
CONFIG_SPIRAM_SPEED_80M=y

# Fuentes LVGL usadas en las dos pantallas
CONFIG_LV_FONT_MONTSERRAT_20=y
CONFIG_LV_FONT_MONTSERRAT_28=y
CONFIG_LV_FONT_MONTSERRAT_36=y
CONFIG_LV_MEM_CUSTOM=y
```

### Notas clave de compatibilidad (ESP-IDF v5.3.1)
* **Driver GT911 con I2C legacy (`driver/i2c.h`):** requiere poner `tp_io_config.scl_speed_hz = 0;` antes de llamar a `esp_lcd_new_panel_io_i2c()`, de lo contrario aborta con `ESP_ERR_INVALID_ARG`.
* **Registro del panel RGB en LVGL:** se utiliza `lv_disp_drv_register()` con buffers en PSRAM (`MALLOC_CAP_SPIRAM`) y callback propio `rgb_flush_cb`, evitando el error `This target does not support RGB` de `lvgl_port_add_disp_rgb()`.
* **Cabeceras requeridas:** incluir `esp_lcd_panel_io.h` y `esp_heap_caps.h` en `ui_main.c`, y `esp_err.h` en `main.c`.