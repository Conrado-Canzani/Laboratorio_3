#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "led_strip.h"
#include "../shared_types.h"

// Parámetros que recibe TASK A al crearse
typedef struct {
    led_strip_handle_t  led_handle;  // handle del LED inicializado en main
    SemaphoreHandle_t   mutex;       // mutex que protege color_actual
    rgb_color_t        *color_actual; // puntero a la variable compartida
} task_a_params_t;

// Función que crea e inicia TASK A
void task_a_start(task_a_params_t *params);