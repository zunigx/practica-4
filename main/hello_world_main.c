/*
- SPDX-FileCopyrightText: 2024 EMH
- SPDX-License-Identifier: CC0-1.0
- Proyecto Combinado: Servidor Web + Control de LED en ESP32
- Descripción:
  - Configura el ESP32 en modo Access Point (AP)
  - Inicia un servidor web simple
  - Permite encender y apagar el LED integrado desde el navegador
*/

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_http_server.h"

// ----------------------------------------------------------
// CONFIGURACIÓN DE HARDWARE
// ----------------------------------------------------------
#define BLINK_GPIO 2   // Pin GPIO del LED integrado

// ----------------------------------------------------------
// CONFIGURACIÓN DE RED DEL ACCESS POINT
// ----------------------------------------------------------
#define WIFI_SSID "ESP32_LED_AP"
#define WIFI_PASS "12345678"
#define MAX_CLIENTS 4

static const char *TAG = "WebServer_LED";

// ----------------------------------------------------------
// PÁGINA PRINCIPAL HTML
// ----------------------------------------------------------
static const char html_page[] =
    "<!DOCTYPE html>"
    "<html>"
    "<head>"
    "<meta charset='UTF-8'>"
    "<title>Control LED ESP32</title>"
    "<style>"
    "body { font-family: Arial; text-align:center; background-color:#f4f4f4; }"
    "h1 { color:#333; }"
    "button { padding:15px 25px; margin:10px; font-size:18px; cursor:pointer; }"
    "</style>"
    "</head>"
    "<body>"
    "<h1>Control de LED en ESP32</h1>"
    "<button onclick=\"fetch('/on')\">Encender LED</button>"
    "<button onclick=\"fetch('/off')\">Apagar LED</button>"
    "</body>"
    "</html>";

// ----------------------------------------------------------
// MANEJADORES HTTP
// ----------------------------------------------------------
esp_err_t root_get_handler(httpd_req_t *req)
{
    httpd_resp_send(req, html_page, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

esp_err_t led_on_handler(httpd_req_t *req)
{
    gpio_set_level(BLINK_GPIO, 1);
    ESP_LOGI(TAG, "LED encendido");
    httpd_resp_sendstr(req, "LED ON");
    return ESP_OK;
}

esp_err_t led_off_handler(httpd_req_t *req)
{
    gpio_set_level(BLINK_GPIO, 0);
    ESP_LOGI(TAG, "LED apagado");
    httpd_resp_sendstr(req, "LED OFF");
    return ESP_OK;
}

// ----------------------------------------------------------
// INICIALIZAR Y ARRANCAR EL SERVIDOR WEB
// ----------------------------------------------------------
httpd_handle_t start_webserver(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    httpd_handle_t server = NULL;

    ESP_LOGI(TAG, "Iniciando servidor HTTP...");

    if (httpd_start(&server, &config) == ESP_OK) {
        // Ruta raíz
        httpd_uri_t root = {
            .uri = "/",
            .method = HTTP_GET,
            .handler = root_get_handler,
            .user_ctx = NULL
        };
        httpd_register_uri_handler(server, &root);

        // Ruta para encender LED
        httpd_uri_t led_on = {
            .uri = "/on",
            .method = HTTP_GET,
            .handler = led_on_handler,
            .user_ctx = NULL
        };
        httpd_register_uri_handler(server, &led_on);

        // Ruta para apagar LED
        httpd_uri_t led_off = {
            .uri = "/off",
            .method = HTTP_GET,
            .handler = led_off_handler,
            .user_ctx = NULL
        };
        httpd_register_uri_handler(server, &led_off);

        ESP_LOGI(TAG, "Servidor web iniciado correctamente.");
    } else {
        ESP_LOGE(TAG, "Error al iniciar el servidor web.");
    }

    return server;
}

// ----------------------------------------------------------
// CONFIGURACIÓN DEL MODO ACCESS POINT
// ----------------------------------------------------------
void wifi_init_softap(void)
{
    esp_netif_create_default_wifi_ap();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    wifi_config_t wifi_config = {
        .ap = {
            .ssid = WIFI_SSID,
            .ssid_len = strlen(WIFI_SSID),
            .channel = 1,
            .password = WIFI_PASS,
            .max_connection = MAX_CLIENTS,
            .authmode = WIFI_AUTH_WPA_WPA2_PSK
        },
    };

    if (strlen(WIFI_PASS) == 0) {
        wifi_config.ap.authmode = WIFI_AUTH_OPEN;
    }

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "--------------------------------------------");
    ESP_LOGI(TAG, "AP iniciado");
    ESP_LOGI(TAG, "SSID: %s", WIFI_SSID);
    ESP_LOGI(TAG, "PASS: %s", WIFI_PASS);
    ESP_LOGI(TAG, "IP por defecto: 192.168.4.1");
    ESP_LOGI(TAG, "--------------------------------------------");
}

// ----------------------------------------------------------
// FUNCIÓN PRINCIPAL
// ----------------------------------------------------------
void app_main(void)
{
    // Inicializar NVS
    ESP_ERROR_CHECK(nvs_flash_init());

    // Inicializar red y eventos
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // Configurar pin LED
    gpio_reset_pin(BLINK_GPIO);
    gpio_set_direction(BLINK_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(BLINK_GPIO, 0); // Iniciar apagado

    // Iniciar Wi-Fi y servidor
    wifi_init_softap();
    start_webserver();

    // Mantener programa activo
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}