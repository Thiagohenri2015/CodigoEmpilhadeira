#ifndef STEPPER_MOTOR_H
#define STEPPER_MOTOR_H

#include "driver/gpio.h"

// Constantes públicas (mesmas do código original)
#define PASSOS_POR_VOLTA 2048  // 1 volta completa = 2048 passos
#define VELOCIDADE_MEDIA 10     // 10ms entre passos
#define VELOCIDADE_RAPIDA 5     // 5ms entre passos
#define VELOCIDADE_DEVAGAR 15   // 15ms entre passos

class StepperMotor {
private:
    // Pinos do motor (encapsulados)
    gpio_num_t _in1, _in2, _in3, _in4;
    
    // Sequência de passos com DUAS BOBINAS ATIVAS (MESMA do original)
    static const int _passos[4][4];
    
    // Estado atual (static para manter entre chamadas, igual ao original)
    static int _passoAtual;
    
    // Tag para logs
    static const char* TAG;
    
public:
    // Construtor
    StepperMotor(gpio_num_t in1, gpio_num_t in2, gpio_num_t in3, gpio_num_t in4);
    
    // Inicialização dos pinos (igual ao setup do original)
    void init();
    
    // Função para girar o motor (EXATAMENTE igual ao original)
    // direcao: 1 = horário, -1 = anti-horário
    // numPassos: número de passos (2048 = 1 volta)
    // delayMs: tempo entre passos (menor = mais rápido)
    void girar(int direcao, int numPassos, int delayMs);
    
    // Função auxiliar para girar voltas completas (igual ao original)
    void girarVoltas(int direcao, int numVoltas, int velocidadeMs);
    
    // Função para parar o motor (desliga tudo)
    void parar();
};

#endif