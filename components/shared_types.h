#pragma once

#include <stdint.h>

// Color del LED (tres canales 0-255)
typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} rgb_color_t;

// Comando que viaja de TASK B a TASK C por la cola
typedef struct {
    rgb_color_t color;   // color a aplicar
    uint32_t    delay_s; // segundos de espera antes de aplicar
} led_command_t;