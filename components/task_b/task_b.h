#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "../shared_types.h"

// Parámetros que recibe TASK B al crearse
typedef struct {
    QueueHandle_t cola;  // cola donde manda los comandos a TASK C
} task_b_params_t;

// Función que crea e inicia TASK B
void task_b_start(task_b_params_t *params);