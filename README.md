# Smart Stock — Empilhadeira

Firmware em C++ (ESP32) da empilhadeira do TCC **Smart Stock**, de Engenharia da Computação. O sistema web de estoque está no repositório [smart-stock-web](https://github.com/Thiagohenri2015/smart-stock-web).

## O que o firmware faz

- Segue uma faixa no chão usando dois sensores analógicos
- Controla dois motores DC por PWM
- Ao confirmar um cruzamento (três leituras seguidas com os dois sensores no preto), para, gira o motor de passo uma volta em cada sentido, faz um giro de 180° e retoma o percurso

## Tecnologias

ESP32 · C++ · ESP-IDF · FreeRTOS · PlatformIO

## Ligações

| Componente | Pinos (GPIO) |
|---|---|
| Motor DC esquerdo | 18, 19 |
| Motor DC direito | 25, 26 |
| Motor de passo (IN1 a IN4) | 4, 16, 17, 21 |
| Sensor esquerdo | 32 |
| Sensor direito | 33 |

## Como executar

Com o [PlatformIO](https://platformio.org/) instalado:

```bash
cd SegueFaixa
pio run --target upload
pio device monitor
```

## Calibração

Em `SegueFaixa/src/main.cpp`, ajuste `limiarEsquerdo`, `limiarDireito`, `velNormal`, `velCurva` e o tempo do giro de 180° conforme o piso e a montagem.

## Autor

[Thiagohenri2015](https://github.com/Thiagohenri2015)
