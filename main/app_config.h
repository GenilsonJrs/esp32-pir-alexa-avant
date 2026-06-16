#pragma once
// =====================================================================
//  Parametros ajustaveis do projeto.
// =====================================================================

// GPIO ligado ao pino OUT do sensor PIR HC-SR501.
// Troque aqui se usar outra placa/pino (ESP32-S3, etc.).
#define PIR_GPIO              4

// Tempo de aquecimento do sensor apos ligar (ignoramos leituras nesse periodo).
// O HC-SR501 precisa estabilizar. 30s em producao reduz disparos falsos no boot.
// Apos ligar a ESP, espere ~30s para o sensor "armar".
#define PIR_WARMUP_SECONDS    30

// Quanto tempo a luz fica ligada apos o ULTIMO movimento detectado.
// Em 15s para os testes iniciais. Depois aumente (ex.: 120 = 2 min).
#define LIGHT_ON_SECONDS      15

// Intervalo de leitura do sensor (ms). 100ms da uma resposta bem agil.
#define POLL_INTERVAL_MS      100
