<h1 align="center">💡 Presença Inteligente com ESP32 + Alexa</h1>

<p align="center">
  Sensor de movimento <b>PIR HC-SR501</b> que <b>liga</b> a lâmpada inteligente
  <b>Avant Neo</b> quando você chega, mantém acesa enquanto você está no ambiente
  e <b>desliga sozinha</b> quando você sai — em tempo real, via <b>SinricPro</b> e
  <b>Alexa</b>.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/ESP32-C3%20%7C%20S3-E7352C?logo=espressif&logoColor=white" alt="ESP32">
  <img src="https://img.shields.io/badge/ESP--IDF-v5.5-blue?logo=espressif&logoColor=white" alt="ESP-IDF">
  <img src="https://img.shields.io/badge/Arduino-as%20component-00979D?logo=arduino&logoColor=white" alt="Arduino as component">
  <img src="https://img.shields.io/badge/Alexa-SinricPro-00CAFF?logo=amazonalexa&logoColor=white" alt="Alexa">
  <img src="https://img.shields.io/badge/license-MIT-green" alt="MIT">
</p>

<p align="center">
  <img src="docs/setup.jpg" alt="Conjunto montado" width="520">
</p>

---

## ✨ O que faz

- 🚶 **Detecta presença** com o sensor PIR e **liga** a luz na hora.
- 🕒 **Mantém acesa** enquanto houver movimento (o timer reinicia a cada detecção).
- 🌙 **Desliga sozinha** após alguns segundos sem movimento (tempo configurável).
- ☁️ **Tempo real** via WebSocket do SinricPro — **sem cota mensal** de requisições.
- 🔌 **Autônomo**: roda em qualquer fonte 5V/USB, sem PC. Reconecta o Wi-Fi sozinho.
- 🔧 **Reutilizável**: pinos, tempos e credenciais ficam isolados em 2 arquivos.

## 🧠 Como funciona

```mermaid
flowchart LR
    PIR["🔴 PIR HC-SR501"] -->|GPIO4 HIGH| ESP["📟 ESP32 (C3/S3)"]
    ESP -->|WebSocket| SP["☁️ SinricPro"]
    SP -->|Sensor de movimento| AL["🟦 Alexa"]
    AL -->|Rotina liga/desliga| LUZ["💡 Luz Avant Neo"]
```

O ESP envia `motion=detected` ao detectar movimento e `motion=notDetected` após
`LIGHT_ON_SECONDS` parado. A Alexa reage a esses estados com duas Rotinas
(ligar / desligar a lâmpada).

### 🛡️ Filtro anti-falso-disparo

O HC-SR501 (jumper em **H**, tempo no mínimo) estica **qualquer** gatilho —
inclusive um pico de ruído RF/térmico — num pulso `HIGH` de ~1,2 s. Por isso
confirmar movimento só pela presença do sinal (ou pela sua duração) deixa a luz
acender sozinha. A confirmação exige **um** de dois critérios, que o ruído não
satisfaz:

1. **Retrigger real** — um `HIGH` contínuo por `PIR_RETRIGGER_MS` (presença de
   verdade segura o OUT alto por vários segundos; o ruído fica em ~1,2 s); **ou**
2. **Dois pulsos na janela** — `PIR_PULSES_TO_CONFIRM` pulsos válidos
   (cada um ≥ `PIR_MIN_PULSE_MS`) dentro de `PIR_PULSE_WINDOW_MS`.

Um pulso isolado de ~1,2 s é registrado como `PULSO isolado` e **ignorado**.
Um resumo periódico (`[STATS]`) conta ruídos × confirmações para calibrar.

## 🛠️ Hardware

| Componente | Detalhe |
|---|---|
| Placa | ESP32-C3 Super Mini (testado) · ESP32-S3 (compatível) |
| Sensor | Módulo PIR **HC-SR501** |
| Lâmpada | **Avant Neo** (Tuya/Smart Life) já integrada à Alexa |
| Extra | Mini protoboard e jumpers |

<p align="center">
  <img src="docs/esp32.jpg" alt="ESP32-C3 Super Mini" height="210">
  &nbsp;&nbsp;
  <img src="docs/sensor.png" alt="HC-SR501" height="210">
</p>

### Ligações

<p align="center">
  <img src="docs/wiring.svg" alt="Esquemático de ligação" width="600">
</p>

| HC-SR501 | ESP32 | Observação |
|---|---|---|
| **VCC** | **5V** (VBUS/VIN) | ⚠️ No 3V3 o sensor não dispara direito |
| **GND** | **GND** | — |
| **OUT** | **GPIO4** | Saída já é 3,3V, segura para o GPIO |

<p align="center">
  <img src="docs/montagem.jpg" alt="Montagem real" width="380">
</p>

### Ajuste do sensor (trimpots + jumper)

| Ajuste | Posição | Por quê |
|---|---|---|
| **Tempo (Tx)** | Mínimo (anti-horário) | Quem conta o tempo é o firmware |
| **Sensibilidade (Sx)** | ~2/3 do curso | Pega bem sem disparo falso |
| **Jumper** | **H** (repetível) | Mantém OUT alto enquanto há movimento |

<p align="center">
  <img src="docs/sensor-ajuste.jpg" alt="Posição real dos trimpots e do jumper" width="420">
</p>

> Foto do meu sensor como referência da posição real dos 2 trimpots e do jumper.

## 📦 Dependências

- **ESP-IDF v5.5** ([guia de instalação](https://docs.espressif.com/projects/esp-idf/))
- **arduino-esp32** `3.3.10` — baixado automaticamente (`main/idf_component.yml`)
- **SinricPro** `4.1.0`, **WebSockets** `2.6.1`, **ArduinoJson** `7.4.2` — já incluídos
  em [`components/`](components/) como componentes ESP-IDF (cada um com sua licença).

> O core Arduino entra como **componente do ESP-IDF**: você usa o fluxo `idf.py`
> normal, mas com as APIs do Arduino (WiFi, SinricPro) por dentro.

## ⚙️ Configuração

**1. Credenciais** — copie o template e preencha com os seus dados:

```bash
cp main/secrets.h.example main/secrets.h
```
```c
#define WIFI_SSID        "SEU_WIFI"
#define WIFI_PASS        "SUA_SENHA"
#define APP_KEY          "..."   // SinricPro
#define APP_SECRET       "..."
#define MOTIONSENSOR_ID  "..."
```

**2. Parâmetros** (opcional) — em [`main/app_config.h`](main/app_config.h):

```c
#define PIR_GPIO              4      // pino do sensor (mude p/ outra placa)
#define LIGHT_ON_SECONDS      30     // tempo aceso após o último movimento
#define PIR_WARMUP_SECONDS    30     // aquecimento do PIR no boot

#define PIR_RETRIGGER_MS      1800   // HIGH contínuo que confirma sozinho
#define PIR_PULSES_TO_CONFIRM 2      // nº de pulsos válidos p/ confirmar
#define PIR_MIN_PULSE_MS      200    // duração mínima de um pulso válido
#define PIR_PULSE_WINDOW_MS   10000  // janela p/ os pulsos acima
```

**3. SinricPro + Alexa**
1. Em [sinric.pro](https://sinric.pro), crie um dispositivo **Motion Sensor** e copie `APP_KEY`, `APP_SECRET` e o `Device ID`.
2. No app da **Alexa**, ative a skill **SinricPro** e faça *Discover Devices*.
3. Crie 2 Rotinas: **quando detectar movimento → ligar** a Avant; **quando não detectar → desligar**.

## 🚀 Compilar e gravar

```bash
# ESP32-C3
idf.py set-target esp32c3
idf.py build
idf.py -p PORTA flash monitor

# ESP32-S3
idf.py set-target esp32s3
idf.py -p PORTA flash monitor
```
> No Windows, use o **ESP-IDF PowerShell** e a porta tipo `COM5`. Sair do monitor: `Ctrl + ]`.

## 📋 Evidência (log serial)

```text
I app: Wi-Fi OK em 1799 ms | IP: 192.168.1.104 | RSSI: -51 dBm
I app: [NUVEM] Conectado ao SinricPro!
I app: Sensor pronto. Monitorando movimento no GPIO4.
W app: PULSO isolado: 1245 ms (gap de 10745 ms desde o pulso anterior).
I app: [STATS] ultimos 60 s: 0 glitch(es), 1 pulso(s) isolado(s), 0 confirmacao(oes).
I app: Movimento CONFIRMADO (HIGH retriggerado). Enviando motion=detected (ligar)...
I app: Sem movimento por 30 s. Enviando motion=notDetected (desligar)...
```

## 🔒 Nota técnica (NOSSL)

O WebSocket roda **sem TLS (porta 80)** — definido por `SINRICPRO_NOSSL` em
[`components/SinricPro/CMakeLists.txt`](components/SinricPro/CMakeLists.txt) — porque o
`WiFiClientSecure` do arduino-esp32 trava o handshake TLS neste build. As mensagens
continuam **assinadas por HMAC** (o `APP_SECRET` nunca trafega e há proteção
anti-replay), então o controle continua autenticado.

## 📚 Referências e datasheets

- 📄 [ESP32-C3 — Datasheet (PDF)](https://www.espressif.com/sites/default/files/documentation/esp32-c3_datasheet_en.pdf)
- 📄 [ESP32-S3 — Datasheet (PDF)](https://www.espressif.com/sites/default/files/documentation/esp32-s3_datasheet_en.pdf)
- 📄 [HC-SR501 — Pinagem e datasheet (Components101)](https://components101.com/sensors/hc-sr501-pir-sensor)
- 🔌 [arduino-esp32](https://github.com/espressif/arduino-esp32) · [SinricPro SDK](https://github.com/sinricpro/esp8266-esp32-sdk) · [ESP-IDF](https://docs.espressif.com/projects/esp-idf/)

## 📁 Estrutura

```
.
├── main/
│   ├── main.cpp              # lógica (setup/loop)
│   ├── app_config.h          # pino e tempos
│   ├── secrets.h.example     # modelo de credenciais
│   └── idf_component.yml      # dependência arduino-esp32
├── components/                # SinricPro, WebSockets, ArduinoJson
├── docs/                      # imagens e esquemático
├── partitions.csv             # app de 3 MB
└── sdkconfig.defaults         # configs (PSK, cert bundle, Arduino...)
```

## 📝 Licença

[MIT](LICENSE) — use, modifique e compartilhe à vontade. As bibliotecas em
`components/` mantêm suas licenças originais.
