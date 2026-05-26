#include "task_a.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "TASK_A";

static void task_a(void *pvParameters) {
    task_a_params_t *p = (task_a_params_t *)pvParameters;

    ESP_LOGI(TAG, "Iniciando parpadeo del LED");

    while (1) {
        // 1. Leer el color actual de forma segura
        rgb_color_t color;
        xSemaphoreTake(p->mutex, portMAX_DELAY);
            color = *(p->color_actual);  // copiamos el color
        xSemaphoreGive(p->mutex);

        // 2. Encender el LED con ese color durante 500ms
        led_strip_set_pixel(p->led_handle, 0, color.r, color.g, color.b);
        led_strip_refresh(p->led_handle);
        ESP_LOGI(TAG, "LED encendido: R=%d G=%d B=%d", color.r, color.g, color.b);
        vTaskDelay(pdMS_TO_TICKS(500));

        // 3. Apagar el LED durante 500ms
        led_strip_clear(p->led_handle);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void task_a_start(task_a_params_t *params) {
    xTaskCreate(
        task_a,
        "task_a",
        4096,
        (void *)params,
        tskIDLE_PRIORITY + 1,  // prioridad más baja
        NULL
    );
}