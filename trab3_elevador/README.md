# Trabalho 3 — Controle e monitoramento do elevador pelo celular

App Android e firmware ESP32 que controlam o elevador de dois andares do Trabalho 2. Pelo app, o usuário chama o Térreo ou o 1º andar e acompanha a posição e o estado do elevador. O ESP32 valida cada chamada, move o motor e publica as atualizações. Os botões físicos continuam funcionando, e o movimento acionado por eles também aparece no celular.

A comunicação usa MQTT com TLS num broker EMQX Cloud, como no exemplo da aula da Semana 15.

```
App Android  ──comando──▶  EMQX Cloud  ──▶  ESP32  ──▶  motor, LEDs, OLED
             ◀──estado───              ◀──           ◀──  botões, fins de curso
```

## Estrutura

| Pasta/arquivo | Conteúdo |
|---|---|
| [`PROTOCOLO.md`](PROTOCOLO.md) | Contrato MQTT: tópicos, payloads JSON e regras |
| [`firmware/elevador_mqtt/`](firmware/elevador_mqtt) | Sketch Arduino do ESP32 |
| [`app/`](app) | Projeto Android (Kotlin, Views, minSdk 29) |

## Requisitos atendidos

| Código | Como é atendido |
|---|---|
| RF01 | App e ESP32 se conectam por Wi-Fi ao broker MQTT (TLS, porta 8883). |
| RF02 | Um botão de chamada por andar no app. |
| RF03 | Parado, o app mostra o andar informado pelo ESP32. |
| RF04 | Em movimento, mostra "Subindo para o 1º andar" ou "Descendo para o Térreo". O andar só muda quando o fim de curso do destino é acionado. |
| RF05 | O ESP32 publica o estado a cada mudança e a cada 5 s; o app assina o tópico. |
| RF06 | Cada chamada leva um `id`; o ESP32 responde com o mesmo `id` e o resultado (aceita, já no andar, ocupado, inválida, indisponível). Sem resposta em 5 s, o app avisa. |
| RF07 | OLED, LEDs e MQTT leem o mesmo estado, identificado por um `seq` crescente. |
| RF08 | Chamadas pelos botões físicos passam pela mesma lógica e o app mostra a origem ("pelo botão"). |
| RF09 | O app avisa quando perde o broker e quando o elevador fica offline (Last Will ou 15 s sem atualização). |
| RF10 | Ao reconectar, o app assina de novo os tópicos e pede o estado atual em `elevador/consulta`. |

### Regras de controle

- **Chamada ao andar atual:** resposta `JA_NO_ANDAR`, sem movimento.
- **Chamada durante o deslocamento:** recusada como `OCUPADO`, sem fila.
- **Chamada local ou remota:** as duas passam por `Elevator::call()`. Comando inválido não move o elevador.
- **Perda de conexão:** a rede roda numa tarefa FreeRTOS separada, então o controle local continua e o motor nunca fica ligado sem supervisão. Há timeout de segurança de 15 s por movimento.
- **Reconexão:** comandos não são retidos, as duas pontas usam *clean session* e o app não guarda fila. Chamadas antigas nunca são reenviadas.
- **Tempo do motor:** o app só pede o andar. Quem liga e desliga o motor é o ESP32, pelos fins de curso.

## Hardware

| Componente | GPIO |
|---|---|
| Ponte H (IN1 / IN2) | 25 / 26 |
| Fim de curso do Térreo / do 1º andar | 32 / 33 |
| Botão de chamada do Térreo / do 1º andar | 18 / 19 |
| LED do Térreo / do 1º andar | 16 / 17 |
| OLED SSD1306 128x64 I2C (SDA / SCL) | 22 / 23 |

Botões e fins de curso usam `INPUT_PULLUP` e são ativos em nível baixo. Para mudar a pinagem, edite [`config.h`](firmware/elevador_mqtt/config.h).

LEDs: aceso fixo indica o elevador parado naquele andar; piscando indica o destino em movimento; os dois piscando rápido indicam erro.

## Firmware

### Organização

| Arquivo | Responsabilidade |
|---|---|
| `elevador_mqtt.ino` | Monta os objetos; `setup()` e `loop()` curtos |
| `Elevator` | Máquina de estados (INICIANDO, PARADO, SUBINDO, DESCENDO, ERRO) e validação das chamadas |
| `Motor` | Ponte H, com pausa ao inverter o sentido |
| `DebouncedInput` / `Buttons` | Debounce dos botões e fins de curso |
| `Indicators` | OLED e LEDs |
| `LinkChannel` | Ponte entre o loop de controle e a tarefa de rede (mutex e filas FreeRTOS) |
| `MqttLink` | Wi-Fi, NTP e MQTT, numa tarefa no núcleo 0 |
| `ProtocolCodec` | Conversão para JSON e a partir dele (ArduinoJson) |

### Compilar e gravar

Dependências: core `esp32:esp32` 3.3.x e as bibliotecas `PubSubClient`, `ArduinoJson` 7, `Adafruit SSD1306` e `Adafruit GFX`.

1. Preencha Wi-Fi e credenciais do EMQX em `firmware/elevador_mqtt/secrets.h` (modelo em `secrets.example.h`).
2. Compile e grave:

```bash
arduino-cli lib install PubSubClient ArduinoJson "Adafruit SSD1306" "Adafruit GFX Library"
arduino-cli compile -b esp32:esp32:esp32 firmware/elevador_mqtt
arduino-cli upload -p /dev/ttyUSB0 -b esp32:esp32:esp32 firmware/elevador_mqtt
```

Ao ligar, se nenhum fim de curso estiver acionado, o elevador desce até o Térreo para descobrir a posição. Do estado de ERRO ele sai quando um fim de curso é acionado de novo ou quando a placa reinicia.

## App Android

### Organização

| Classe | Responsabilidade |
|---|---|
| `ElevatorMqttClient` | Conexão Paho, reconexão com espera crescente (1 s até 30 s), publicação e assinatura |
| `ElevatorController` | Regras do app: chamada pendente e timeout, presença do elevador, `seq` |
| `ElevatorState` / `CallResponse` | Modelos e leitura do JSON |
| `MainActivity` | Só desenha o `ElevatorViewState` |
| `BrokerConfig` / `Topics` | Endereço, credenciais e tópicos |

### Compilar

1. Preencha `BROKER URL`, usuário e senha em `app/app/src/main/java/br/ufpr/elevador/BrokerConfig.kt`.
2. Crie `app/local.properties` com `sdk.dir=<caminho do Android SDK>`, ou abra a pasta `app/` no Android Studio.
3. Compile:

```bash
cd app
./gradlew assembleDebug testDebugUnitTest
```

O APK sai em `app/app/build/outputs/apk/debug/app-debug.apk`.

## Testando sem o app

No [MQTTX](https://mqttx.app), conecte ao broker e:

- assine `elevador/#`;
- publique `{"id":"teste-1","andar":1}` em `elevador/comando` e veja a resposta em `elevador/resposta`;
- publique `ESTADO` em `elevador/consulta` para forçar a publicação do estado.
