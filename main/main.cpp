// =====================================================================
//  Automacao: PIR HC-SR501 -> SinricPro (WebSocket) -> Alexa -> Luz Avant
//
//  - Detecta movimento no GPIO4
//  - Ao detectar: envia motion=detected (a Rotina da Alexa LIGA a luz)
//  - Enquanto houver movimento, o timer de desligar e reiniciado
//  - Apos LIGHT_ON_SECONDS sem movimento: motion=notDetected (DESLIGA)
//
//  Roda como sketch Arduino (setup/loop) sobre o ESP-IDF.
// =====================================================================
#include <Arduino.h>
#include <WiFi.h>
#include "SinricPro.h"
#include "SinricProMotionsensor.h"
#include "esp_log.h"

#include "secrets.h"
#include "app_config.h"

static const char *TAG = "app";

static bool    light_on       = false;  // estado logico (nosso) da luz
static int64_t last_motion_ms = 0;      // ms do ultimo movimento
static int     prev_level     = -1;     // para logar bordas do sinal
static uint32_t wifi_retry_ms = 0;      // watchdog de Wi-Fi

void setup()
{
    pinMode(PIR_GPIO, INPUT);
    ESP_LOGI(TAG, "=== PIR + SinricPro (Arduino sobre ESP-IDF) ===");

    // --- Wi-Fi ---
    WiFi.setAutoReconnect(true);
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);   // desliga o power-save: conexao mais rapida e TLS estavel
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    ESP_LOGI(TAG, "Conectando ao Wi-Fi \"%s\"...", WIFI_SSID);
    uint32_t t0 = millis();
    uint32_t lastWarn = t0;
    while (WiFi.status() != WL_CONNECTED) {
        delay(300);
        if (millis() - lastWarn > 10000) {
            ESP_LOGW(TAG, "Wi-Fi ainda conectando (%lu s)...",
                     (unsigned long) ((millis() - t0) / 1000));
            lastWarn = millis();
        }
    }
    ESP_LOGI(TAG, "Wi-Fi OK em %lu ms | IP: %s | RSSI: %d dBm",
             (unsigned long) (millis() - t0),
             WiFi.localIP().toString().c_str(), (int) WiFi.RSSI());

    // --- SinricPro ---
    // Registra o dispositivo ANTES do begin(): assim o deviceId ja entra no
    // header da conexao e o servidor nao precisa reconectar para atualiza-lo.
    SinricProMotionsensor &sensorReg = SinricPro[MOTIONSENSOR_ID];
    (void) sensorReg;

    SinricPro.onConnected([]() { ESP_LOGI(TAG, "[NUVEM] Conectado ao SinricPro!"); });
    SinricPro.onDisconnected([]() { ESP_LOGW(TAG, "[NUVEM] Desconectado do SinricPro."); });
    SinricPro.begin(APP_KEY, APP_SECRET);

    // --- Aquecimento do PIR adiantando a conexao com a nuvem em paralelo ---
    ESP_LOGI(TAG, "Aquecendo PIR (%d s) e negociando a nuvem...", PIR_WARMUP_SECONDS);
    uint32_t warm = millis();
    while (millis() - warm < (uint32_t) PIR_WARMUP_SECONDS * 1000) {
        SinricPro.handle();
        delay(10);
    }
    ESP_LOGI(TAG, "Sensor pronto. Monitorando movimento no GPIO%d.", PIR_GPIO);
}

void loop()
{
    // Watchdog simples de Wi-Fi (alem do autoReconnect)
    if (WiFi.status() != WL_CONNECTED) {
        uint32_t now = millis();
        if (now - wifi_retry_ms >= 10000) {
            ESP_LOGW(TAG, "[ALERTA] Wi-Fi caiu. Reconectando...");
            WiFi.reconnect();
            wifi_retry_ms = now;
        }
        delay(10);
        return;
    }

    SinricPro.handle();   // mantem o WebSocket vivo

    int     level = digitalRead(PIR_GPIO);
    int64_t now   = (int64_t) millis();

    // Log de diagnostico em cada transicao do sensor
    if (level != prev_level) {
        ESP_LOGI(TAG, "PIR -> %s  (t=%lld ms)",
                 level ? "HIGH (movimento)" : "LOW (parado)", (long long) now);
        prev_level = level;
    }

    SinricProMotionsensor &sensor = SinricPro[MOTIONSENSOR_ID];

    if (level == HIGH) {
        last_motion_ms = now;
        if (!light_on) {
            ESP_LOGI(TAG, "Movimento! Enviando motion=detected (ligar)...");
            sensor.sendMotionEvent(true);
            light_on = true;
        }
    }

    if (light_on && (now - last_motion_ms) >= (int64_t) LIGHT_ON_SECONDS * 1000) {
        ESP_LOGI(TAG, "Sem movimento por %d s. Enviando motion=notDetected (desligar)...",
                 LIGHT_ON_SECONDS);
        sensor.sendMotionEvent(false);
        light_on = false;
    }

    delay(POLL_INTERVAL_MS);
}
