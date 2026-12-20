#include "ui_main.h"
#include "esp_log.h"
#include "esp_err.h"

void app_main(void)
{
    ESP_LOGI("APP", "Arrancando HMI Waveshare 7 Rev1.2...");
    ESP_ERROR_CHECK(ui_main_init());
} 