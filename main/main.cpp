#include <Arduino.h>
#include <WiFi.h>
#include "SinricPro.h"
#include "SinricProMotionsensor.h"
#include "esp_log.h"

#include "secrets.h"
#include "app_config.h"

static const char *TAG = "app";

static bool     light_on        = false;
static int64_t  last_motion_ms  = 0;
static int      prev_level      = -1;
static uint32_t wifi_retry_ms   = 0;

static int64_t  high_start_ms       = 0;
static bool     pulse_valid         = false;
static bool     pulse_confirmed     = false;
static int64_t  last_valid_start_ms = 0;
static int64_t  last_valid_end_ms   = 0;

static uint32_t stat_glitches   = 0;
static uint32_t stat_singles    = 0;
static uint32_t stat_confirmed  = 0;
static int64_t  stat_window_ms  = 0;

static void confirm_motion(int64_t now, const char *reason)
{
    pulse_confirmed = true;
    stat_confirmed++;
    last_motion_ms  = now;
    if (!light_on) {
        ESP_LOGI(TAG, "Movimento CONFIRMADO (%s). Enviando motion=detected (ligar)...", reason);
        SinricProMotionsensor &sensor = SinricPro[MOTIONSENSOR_ID];
        sensor.sendMotionEvent(true);
        light_on = true;
    }
}

void setup()
{
    pinMode(PIR_GPIO, INPUT_PULLDOWN);
    ESP_LOGI(TAG, "=== PIR + SinricPro (Arduino sobre ESP-IDF) ===");
    ESP_LOGI(TAG, "Filtro: retrigger >= %d ms OU %d pulsos validos (>= %d ms) em %d ms.",
             PIR_RETRIGGER_MS, PIR_PULSES_TO_CONFIRM, PIR_MIN_PULSE_MS, PIR_PULSE_WINDOW_MS);

    WiFi.setAutoReconnect(true);
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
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

    SinricProMotionsensor &sensorReg = SinricPro[MOTIONSENSOR_ID];
    (void) sensorReg;

    SinricPro.onConnected([]() { ESP_LOGI(TAG, "[NUVEM] Conectado ao SinricPro!"); });
    SinricPro.onDisconnected([]() { ESP_LOGW(TAG, "[NUVEM] Desconectado do SinricPro."); });
    SinricPro.begin(APP_KEY, APP_SECRET);

    ESP_LOGI(TAG, "Aquecendo PIR (%d s) e negociando a nuvem...", PIR_WARMUP_SECONDS);
    uint32_t warm = millis();
    while (millis() - warm < (uint32_t) PIR_WARMUP_SECONDS * 1000) {
        SinricPro.handle();
        delay(10);
    }
    stat_window_ms = (int64_t) millis();
    ESP_LOGI(TAG, "Sensor pronto. Monitorando movimento no GPIO%d.", PIR_GPIO);
}

void loop()
{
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

    SinricPro.handle();

    int     level = digitalRead(PIR_GPIO);
    int64_t now   = (int64_t) millis();

    if (level != prev_level) {
        if (level == HIGH) {
            high_start_ms   = now;
            pulse_valid     = false;
            pulse_confirmed = false;
        } else if (prev_level == HIGH) {
            int64_t dur = now - high_start_ms;
            if (!pulse_valid) {
                stat_glitches++;
                if (PIR_GLITCH_LOG)
                    ESP_LOGW(TAG, "GLITCH: pulso de %lld ms < %d ms (ignorado).",
                             (long long) dur, PIR_MIN_PULSE_MS);
            } else {
                if (!pulse_confirmed)
                    stat_singles++;
                if (PIR_GLITCH_LOG)
                    ESP_LOGI(TAG, "PULSO %s: %lld ms (gap de %lld ms desde o pulso anterior).",
                             pulse_confirmed ? "confirmado" : "isolado",
                             (long long) dur,
                             last_valid_end_ms > 0
                                 ? (long long) (high_start_ms - last_valid_end_ms)
                                 : (long long) -1);
                last_valid_end_ms = now;
            }
        }
        prev_level = level;
    }

    if (level == HIGH) {
        int64_t held = now - high_start_ms;

        if (!pulse_valid && held >= (int64_t) PIR_MIN_PULSE_MS) {
            pulse_valid = true;
            if (!pulse_confirmed && PIR_PULSES_TO_CONFIRM > 1 &&
                last_valid_start_ms > 0 &&
                (high_start_ms - last_valid_start_ms) <= (int64_t) PIR_PULSE_WINDOW_MS) {
                confirm_motion(now, "2 pulsos na janela");
            }
            last_valid_start_ms = high_start_ms;
        }

        if (!pulse_confirmed && pulse_valid && held >= (int64_t) PIR_RETRIGGER_MS) {
            confirm_motion(now, "HIGH retriggerado");
        }

        if (pulse_confirmed) {
            last_motion_ms = now;
        } else if (pulse_valid && light_on && !LIGHT_REFRESH_NEEDS_CONFIRM) {
            last_motion_ms = now;
        }
    }

    if (light_on && (now - last_motion_ms) >= (int64_t) LIGHT_ON_SECONDS * 1000) {
        ESP_LOGI(TAG, "Sem movimento por %d s. Enviando motion=notDetected (desligar)...",
                 LIGHT_ON_SECONDS);
        SinricProMotionsensor &sensor = SinricPro[MOTIONSENSOR_ID];
        sensor.sendMotionEvent(false);
        light_on = false;
    }

    if (now - stat_window_ms >= (int64_t) STATS_INTERVAL_SECONDS * 1000) {
        ESP_LOGI(TAG, "[STATS] ultimos %d s: %lu glitch(es), %lu pulso(s) isolado(s), %lu confirmacao(oes).",
                 STATS_INTERVAL_SECONDS,
                 (unsigned long) stat_glitches,
                 (unsigned long) stat_singles,
                 (unsigned long) stat_confirmed);
        stat_glitches  = 0;
        stat_singles   = 0;
        stat_confirmed = 0;
        stat_window_ms = now;
    }

    delay(POLL_INTERVAL_MS);
}
