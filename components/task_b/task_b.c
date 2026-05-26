#include "task_b.h"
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
// Configuración de la UART
//#define UART_NUM        UART_NUM_1
//#define UART_BAUD_RATE  115200
//#define UART_TX_PIN     17
//#define UART_RX_PIN     18
//#define UART_BUF_SIZE   256

// Inicializa la UART1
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
}