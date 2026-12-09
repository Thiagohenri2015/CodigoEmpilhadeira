# Smart Stock — Empilhadeira

Protótipo de empilhadeira robótica controlada por IoT, feito com ESP32. É a parte física do TCC **Sistema IoT microcontrolado para alocação de cargas e produtos em estoque** (Engenharia da Computação, Univap, 2026).

O sistema web que envia os comandos está em [smart-stock-web](https://github.com/Thiagohenri2015/smart-stock-web).

![Empilhadeira pronta](docs/fotos/empilhadeira-pronta.jpg)

## Como funciona

1. O operador registra uma entrada ou saída no sistema web.
2. A API publica `ENTRADA` ou `SAIDA` no tópico MQTT `tcc/operacoes` (broker Mosquitto).
3. A empilhadeira pega a carga, faz o giro de 180° e segue a faixa preta.
4. Um segundo ESP32, com sensores ultrassônicos na pista, detecta a chegada e publica `Chegou`.
5. A empilhadeira para e deposita a carga.

![Fluxo de comunicação](docs/diagramas/fluxo-de-comunicacao.jpg)

![Protótipo na pista](docs/fotos/prototipo-na-pista.jpg)

## Estrutura

```
segue_faixa/   firmware da empilhadeira
Sensor_loc/    firmware dos sensores ultrassônicos da pista
testes/        testes isolados de motores e sensores
simulador/     script Python que simula as mensagens MQTT
docs/          monografia, apresentação, fotos e diagramas
```

## Hardware e tecnologias

ESP32 · C++ (framework Arduino) · MQTT · 2 motores DC com ponte H L9110S · motor de passo 28BYJ-48 com ULN2003 · 2 sensores TCRT-5000 · sensores ultrassônicos · empilhadeira de brinquedo adaptada

| Empilhadeira | GPIO |
|---|---|
| Motor direito | 18, 19 |
| Motor esquerdo | 25, 26 |
| Motor de passo (IN1–IN4) | 4, 16, 17, 21 |
| Sensor de faixa esquerdo | 33 |
| Sensor de faixa direito | 32 |

| Sensores da pista | TRIG | ECHO |
|---|---|---|
| Entrada | 19 | 18 |
| Saída | 26 | 27 |

## Como executar

1. Na Arduino IDE, instale o suporte a ESP32 e as bibliotecas `PubSubClient` e `AccelStepper`.
2. Inicie o Mosquitto na porta 1885, acessível na sua rede local.
3. Em `segue_faixa.ino` e `Sensor_loc.ino`, preencha `ssid`, `password` e `mqtt_server` (IP do broker).
4. Grave cada sketch em um ESP32.

Para testar sem o sistema web: `pip install paho-mqtt` e `python simulador/mocagem_teste.py` (ajuste o IP no início do arquivo).

## Montagem

| | |
|---|---|
| ![Motores DC](docs/fotos/motores-dc.jpg) Motores DC | ![Ponte H](docs/fotos/ponte-h.jpg) Ponte H |
| ![Sensores](docs/fotos/sensores-infravermelhos.jpg) Sensores de faixa | ![Motor de passo](docs/fotos/motor-de-passo.jpg) Motor de passo |
| ![Montagem aberta](docs/fotos/montagem-aberta.jpg) Montagem aberta | |

Esquemas de ligação: [motores DC](docs/diagramas/ligacao-motores-dc.jpg) e [motor de passo](docs/diagramas/ligacao-motor-de-passo.jpg).

## Documentação

- [Monografia](docs/monografia.pdf)
- [Apresentação](docs/apresentacao.pdf)

## Limitações atuais

Percurso curto e uma única prateleira.

## Autoria

Thiago Henrique do Couto Pereira, com colaboração de Uriel da Conceição. Orientador: Prof. Me. Hélio Lourenço Esperidião Ferreira.
