#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "../shared_types.h"

// Parámetros que recibe TASK C al crearse
typedef struct {
    QueueHandle_t     cola;          // cola donde recibe comandos de TASK B
    SemaphoreHandle_t mutex;         // mutex que protege color_actual
    rgb_color_t      *color_actual;  // puntero a la variable compartida
} task_c_params_t;

// Función que crea e inicia TASK C
void task_c_start(task_c_params_t *params);