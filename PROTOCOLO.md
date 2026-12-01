# Trabalho 3 — Protocolo MQTT do elevador

Broker: EMQX Cloud (TLS, porta 8883, usuário/senha do grupo). Cada cliente tem seu próprio Client ID.
Andares: `0` = Térreo, `1` = 1º andar. Payloads em JSON UTF-8.

| Tópico | Quem publica | Retain | QoS | Payload |
|---|---|---|---|---|
| `elevador/estado` | ESP32 | sim | 0 | `{"estado":"PARADO","andar":0,"destino":null,"origem":null,"seq":12}` |
| `elevador/comando` | App | não | 1 | `{"id":"<uuid>","andar":1}` |
| `elevador/resposta` | ESP32 | não | 0 | `{"id":"<uuid>","andar":1,"resultado":"ACEITA"}` |
| `elevador/consulta` | App | não | 1 | `ESTADO` (texto puro) |
| `elevador/conexao` | ESP32 (+ Last Will) | sim | 0 | `online` / `offline` (texto puro) |

## `elevador/estado`

- `estado`: `INICIANDO` | `PARADO` | `SUBINDO` | `DESCENDO` | `ERRO`
- `andar`: `0` | `1` | `null`. É `null` enquanto o elevador se move: só vira o andar de destino quando o fim de curso do destino é acionado (nunca chegada antecipada).
- `destino`: `0` | `1` | `null`. Preenchido só em `SUBINDO`/`DESCENDO`.
- `origem`: `"APP"` | `"BOTAO"` | `null` — quem disparou o movimento atual/último.
- `seq`: inteiro crescente a cada mudança de estado. O app ignora `seq` menor que o último visto; como o `seq` reinicia no reboot do ESP32, o app zera essa referência a cada nova sessão MQTT, quando recebe `elevador/conexao = online` e quando chega `INICIANDO`.
- Publicado (retido) a cada mudança de estado e também a cada 5 s (heartbeat).

## `elevador/comando` → `elevador/resposta`

O ESP32 valida com a **mesma função** usada pelos botões físicos e responde com o mesmo `id`:

| Situação | `resultado` | Movimento |
|---|---|---|
| Andar válido, elevador parado em outro andar | `ACEITA` | sim |
| Chamada ao andar atual | `JA_NO_ANDAR` | não |
| Elevador em deslocamento | `OCUPADO` | não (sem fila) |
| JSON inválido / andar fora de 0..1 | `INVALIDA` | não |
| Elevador em `ERRO` ou `INICIANDO` | `INDISPONIVEL` | não |

## Regras

- O app nunca controla o tempo do motor; só pede o andar. O ESP32 para o motor pelo fim de curso ou por timeout de segurança (→ `ERRO`).
- Perda de Wi-Fi/MQTT no ESP32 não interrompe o controle local (botões, OLED, LEDs, motor continuam pelo loop).
- O app não reenvia chamadas antigas: comandos não são retidos, não há fila no app e o ESP32 conecta com clean session.
- Ao (re)conectar, o app assina `elevador/estado`, `elevador/resposta`, `elevador/conexao` e publica `ESTADO` em `elevador/consulta`; o ESP32 responde republicando o estado.
- `ERRO` (timeout de movimento ou fins de curso conflitantes) só sai quando um fim de curso é acionado de novo com o carro posicionado num andar, ou com reset da placa.
- `elevador/conexao = offline` (Last Will) indica que o ESP32 caiu; o app mostra o elevador como indisponível.
