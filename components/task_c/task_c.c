#include "task_c.h"
#include "freertos/task.h"
#include "freertos/timers.h"
#include "esp_log.h"

static const char *TAG = "TASK_C";

// Contexto que le pasamos al timer via pvTimerID
// Necesitamos más que solo el color, también el mutex y color_actual
typedef struct {
    rgb_color_t       color;         // color a aplicar cuando expire
    SemaphoreHandle_t mutex;         // para proteger color_actual
    rgb_color_t      *color_actual;  // puntero a la variable compartida
} timer_context_t;

// Callback del timer: se ejecuta cuando expira el tiempo
// Corre en el daemon task de FreeRTOS, NO en task_c
static void timer_callback(TimerHandle_t xTimer) {
    // 1. Recuperar el contexto guardado en el timer
    timer_context_t *ctx = (timer_context_t *)pvTimerGetTimerID(xTimer);

    // 2. Tomar el mutex y escribir el nuevo color de forma segura
    xSemaphoreTake(ctx->mutex, portMAX_DELAY);
        *(ctx->color_actual) = ctx->color;
    xSemaphoreGive(ctx->mutex);

    ESP_LOGI(TAG, "Color aplicado: R=%d G=%d B=%d",
             ctx->color.r, ctx->color.g, ctx->color.b);

    // 3. Liberar la memoria reservada en task_c
    vPortFree(ctx);

    // 4. Eliminar el timer para no dejar recursos ocupados
    xTimerDelete(xTimer, 0);
}

static void task_c(void *pvParameters) {
    task_c_params_t *p = (task_c_params_t *)pvParameters;

    ESP_LOGI(TAG, "Esperando comandos en la cola...");

    while (1) {
        // Basado en el ejemplo oficial de FreeRTOS de colas con structs
        // Recibe una copia completa del led_command_t enviado por TASK B
        led_command_t cmd;
        if (xQueueReceive(p->cola, &cmd, portMAX_DELAY) == pdPASS) {

            ESP_LOGI(TAG, "Comando recibido: R=%d G=%d B=%d delay=%lus",
                     cmd.color.r, cmd.color.g, cmd.color.b, cmd.delay_s);

            // Reservar memoria para el contexto del timer
            timer_context_t *ctx = pvPortMalloc(sizeof(timer_context_t));
            if (ctx == NULL) {
                ESP_LOGE(TAG, "Sin memoria para crear el timer");
                continue;
            }

            // Copiar los datos al contexto
            ctx->color        = cmd.color;
            ctx->mutex        = p->mutex;
            ctx->color_actual = p->color_actual;

            // Crear el timer one-shot con el período en ticks
            TickType_t periodo = pdMS_TO_TICKS(cmd.delay_s * 1000);
            TimerHandle_t timer = xTimerCreate(
                "color_timer",   // nombre para debug
                periodo,         // tiempo hasta que dispara
                pdFALSE,         // pdFALSE = one-shot, pdTRUE = auto-reload
                (void *)ctx,     // pvTimerID = contexto para el callback
                timer_callback   // función a ejecutar cuando expire
            );

            if (timer == NULL) {
                ESP_LOGE(TAG, "No se pudo crear el timer");
                vPortFree(ctx);
                continue;
            }

            // Arrancar el timer
            xTimerStart(timer, 0);
            ESP_LOGI(TAG, "Timer creado, expira en %lus", cmd.delay_s);
        }
    }
}

void task_c_start(task_c_params_t *params) {
    xTaskCreate(
        task_c,
        "task_c",
        4096,
        (void *)params,
        tskIDLE_PRIORITY + 2,  // prioridad intermedia entre B y A
        NULL
    );
}