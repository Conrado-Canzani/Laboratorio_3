/*#include "task_b.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "TASK_B";

// Configuración de la UART
#define UART_NUM        UART_NUM_0   // mismo canal que los logs
#define UART_TX_PIN     UART_PIN_NO_CHANGE  // usar pines por defecto
#define UART_RX_PIN     UART_PIN_NO_CHANGE  // usar pines por defecto
#define UART_BUF_SIZE   256

// Inicializa la UART0
static void uart_init(void) {
    uart_config_t config = {
        .baud_rate  = 115200,
        .data_bits  = UART_DATA_8_BITS,
        .parity     = UART_PARITY_DISABLE,
        .stop_bits  = UART_STOP_BITS_1,
        .flow_ctrl  = UART_HW_FLOWCTRL_DISABLE,
    };
    uart_driver_install(UART_NUM, UART_BUF_SIZE * 2, 0, 0, NULL, 0);
    uart_param_config(UART_NUM, &config);
    // No llamamos uart_set_pin porque usamos los pines por defecto
}

// Convierte un string de color a rgb_color_t
// Devuelve true si el color es válido, false si no
static bool parsear_color(const char *color_str, rgb_color_t *color) {
    if (strcmp(color_str, "ROJO") == 0) {
        color->r = 255; color->g = 0;   color->b = 0;
    } else if (strcmp(color_str, "VERDE") == 0) {
        color->r = 0;   color->g = 255; color->b = 0;
    } else if (strcmp(color_str, "AZUL") == 0) {
        color->r = 0;   color->g = 0;   color->b = 255;
    } else if (strcmp(color_str, "BLANCO") == 0) {
        color->r = 255; color->g = 255; color->b = 255;
    } else {
        return false;  // color desconocido
    }
    return true;
}

static void task_b(void *pvParameters) {
    task_b_params_t *p = (task_b_params_t *)pvParameters;

    uart_init();
    ESP_LOGI(TAG, "UART inicializada, esperando comandos...");

    char linea[UART_BUF_SIZE];
    int  pos = 0;  // posición actual en el buffer

    while (1) {
        // Leer un byte por vez
        uint8_t byte;
        int leidos = uart_read_bytes(UART_NUM, &byte, 1, portMAX_DELAY);

        if (leidos <= 0) continue;

        // Acumular bytes hasta encontrar '\n'
        if (byte == '\n' || byte == '\r') {
            if (pos == 0) continue;  // línea vacía, ignorar

            linea[pos] = '\0';  // terminar el string
            pos = 0;            // resetear para el próximo comando

            ESP_LOGI(TAG, "Línea recibida: '%s'", linea);

            // Parsear el comando
            char     color_str[16];
            uint32_t delay_s;

            if (sscanf(linea, "%15s %lu", color_str, &delay_s) != 2) {
                ESP_LOGW(TAG, "Formato incorrecto: '%s'", linea);
                continue;
            }

            // Convertir el color
            led_command_t cmd = {0};
            cmd.delay_s = delay_s;

            if (!parsear_color(color_str, &cmd.color)) {
                ESP_LOGW(TAG, "Color desconocido: '%s'", color_str);
                continue;
            }

            ESP_LOGI(TAG, "Comando parseado: %s R=%d G=%d B=%d delay=%lus",
                     color_str, cmd.color.r, cmd.color.g, cmd.color.b, cmd.delay_s);

            // Por ahora solo logueamos, en Etapa 3 mandamos a la cola
            // xQueueSend(p->cola, &cmd, pdMS_TO_TICKS(100));

            // Confirmación
            char confirmacion[64];
            snprintf(confirmacion, sizeof(confirmacion), 
                     "OK: %s en %lus\n", color_str, delay_s);
            uart_write_bytes(UART_NUM, confirmacion, strlen(confirmacion));

        } else {
            // Guardar el byte si no llenamos el buffer
            if (pos < UART_BUF_SIZE - 1) {
                linea[pos++] = (char)byte;
            }
        }
    }
}

void task_b_start(task_b_params_t *params) {
    xTaskCreate(
        task_b,
        "task_b",
        4096,
        (void *)params,
        tskIDLE_PRIORITY + 3,  // prioridad más alta
        NULL
    );
}*/
#include "task_b.h"
#include "freertos/task.h"
#include "driver/uart.h"
//#include "driver/gpio.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>

static const char *TAG = "TASK_B";

#define UART_NUM        UART_NUM_0
#define UART_TXD        UART_PIN_NO_CHANGE
#define UART_RXD        UART_PIN_NO_CHANGE
#define UART_RTS        UART_PIN_NO_CHANGE
#define UART_CTS        UART_PIN_NO_CHANGE
#define UART_BAUD_RATE  115200
#define BUF_SIZE        1024

static bool parsear_color(const char *color_str, rgb_color_t *color) {
    if (strcmp(color_str, "ROJO") == 0) {
        color->r = 255; color->g = 0;   color->b = 0;
    } else if (strcmp(color_str, "VERDE") == 0) {
        color->r = 0;   color->g = 255; color->b = 0;
    } else if (strcmp(color_str, "AZUL") == 0) {
        color->r = 0;   color->g = 0;   color->b = 255;
    } else if (strcmp(color_str, "BLANCO") == 0) {
        color->r = 255; color->g = 255; color->b = 255;
    } else {
        return false;
    }
    return true;
}

static void task_b(void *pvParameters) {
    task_b_params_t *p = (task_b_params_t *)pvParameters;

    // Configurar UART (tomado del ejemplo echo)
    uart_config_t uart_config = {
        .baud_rate  = UART_BAUD_RATE,
        .data_bits  = UART_DATA_8_BITS,
        .parity     = UART_PARITY_DISABLE,
        .stop_bits  = UART_STOP_BITS_1,
        .flow_ctrl  = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    ESP_ERROR_CHECK(uart_driver_install(UART_NUM, BUF_SIZE * 2, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(UART_NUM, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(UART_NUM, UART_TXD, UART_RXD, UART_RTS, UART_CTS));

    // Buffer para recibir datos (igual que el ejemplo)
    uint8_t *data = (uint8_t *) pvPortMalloc(BUF_SIZE);

    // Buffer para acumular la línea completa
    char    linea[BUF_SIZE];
    int     pos = 0;

    ESP_LOGI(TAG, "UART inicializada, esperando comandos...");

    while (1) {
        // Leer bytes con timeout de 20ms (igual que el ejemplo)
        int len = uart_read_bytes(UART_NUM, data, BUF_SIZE - 1, pdMS_TO_TICKS(20));

        // Procesar cada byte recibido
        for (int i = 0; i < len; i++) {
            uint8_t byte = data[i];

            if (byte == '\n' || byte == '\r') {
                if (pos == 0) continue;  // línea vacía

                linea[pos] = '\0';  // cerrar el string
                pos = 0;

                ESP_LOGI(TAG, "Línea recibida: '%s'", linea);

                // Parsear
                char     color_str[16];
                uint32_t delay_s;

                if (sscanf(linea, "%15s %lu", color_str, &delay_s) != 2) {
                    ESP_LOGW(TAG, "Formato incorrecto: '%s'", linea);
                    continue;
                }

                led_command_t cmd = {0};
                cmd.delay_s = delay_s;

                if (!parsear_color(color_str, &cmd.color)) {
                    ESP_LOGW(TAG, "Color desconocido: '%s'", color_str);
                    continue;
                }

                ESP_LOGI(TAG, "Comando parseado: %s R=%d G=%d B=%d delay=%lus",
                         color_str, cmd.color.r, cmd.color.g, cmd.color.b, cmd.delay_s);

                // Mandar a la cola
                if (xQueueSend(p->cola, &cmd, pdMS_TO_TICKS(100)) != pdTRUE) {
                    ESP_LOGW(TAG, "Cola llena, comando descartado");
                }

                // Confirmación
                char confirmacion[64];
                snprintf(confirmacion, sizeof(confirmacion),
                         "OK: %s en %lus\n", color_str, delay_s);
                uart_write_bytes(UART_NUM, confirmacion, strlen(confirmacion));

            } else {
                if (pos < BUF_SIZE - 1) {
                    linea[pos++] = (char)byte;
                }
            }
        }
    }
}

void task_b_start(task_b_params_t *params) {
    xTaskCreate(
        task_b,
        "task_b",
        4096,
        (void *)params,
        tskIDLE_PRIORITY + 3,
        NULL
    );
}