#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/queue.h"
#include "led_strip.h"
#include "task_a.h"
#include "task_b.h"
#include "task_c.h"
#include "../components/shared_types.h"

#define LED_GPIO 45

// Variable global compartida entre tareas
static rgb_color_t color_actual = {
    .r = 50,
    .g = 0,
    .b = 0
};

// Mutex que protege color_actual
static SemaphoreHandle_t color_mutex;

void app_main(void) {
    // 1. Inicializar el LED
    led_strip_config_t strip_config = {
        .strip_gpio_num = LED_GPIO,
        .max_leds = 1,
    };
    led_strip_rmt_config_t rmt_config = {
        .resolution_hz = 10 * 1000 * 1000,
    };
    led_strip_handle_t led_handle;
    led_strip_new_rmt_device(&strip_config, &rmt_config, &led_handle);

    // 2. Crear el mutex
    color_mutex = xSemaphoreCreateMutex();

    // 3. Crear la cola de comandos
    QueueHandle_t cola = xQueueCreate(10, sizeof(led_command_t));

    // 4. Armar los parámetros para TASK A
    static task_a_params_t task_a_params = {0};
    task_a_params.led_handle   = led_handle;
    task_a_params.mutex        = color_mutex;
    task_a_params.color_actual = &color_actual;

    // 5. Armar los parámetros para TASK B
    static task_b_params_t task_b_params = {0};
    task_b_params.cola = cola;

    // 6. Armar los parámetros para TASK C
    static task_c_params_t task_c_params = {0};
    task_c_params.cola         = cola;
    task_c_params.mutex        = color_mutex;
    task_c_params.color_actual = &color_actual;

    // 7. Crear las tareas
    task_a_start(&task_a_params);
    task_b_start(&task_b_params);
    task_c_start(&task_c_params);
}