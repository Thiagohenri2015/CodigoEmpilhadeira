#include "StepperMotor.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// Definição dos membros estáticos
const int StepperMotor::_passos[4][4] = {
    {1, 1, 0, 0},  // Passo 1: IN1 e IN2
    {0, 1, 1, 0},  // Passo 2: IN2 e IN3
    {0, 0, 1, 1},  // Passo 3: IN3 e IN4
    {1, 0, 0, 1}   // Passo 4: IN4 e IN1
};

int StepperMotor::_passoAtual = 0;
const char* StepperMotor::TAG = "MOTOR";

// Construtor
StepperMotor::StepperMotor(gpio_num_t in1, gpio_num_t in2, gpio_num_t in3, gpio_num_t in4) {
    _in1 = in1;
    _in2 = in2;
    _in3 = in3;
    _in4 = in4;
}

// Inicialização dos pinos (EXATAMENTE igual ao original)
void StepperMotor::init() {
    ESP_LOGI(TAG, "=== MOTOR 28BYJ-48 INICIALIZADO ===");
    ESP_LOGI(TAG, "Pinos: IN1=%d, IN2=%d, IN3=%d, IN4=%d", _in1, _in2, _in3, _in4);
    ESP_LOGI(TAG, "1 volta completa = %d passos", PASSOS_POR_VOLTA);
    
    // Configuração dos pinos (igual ao original)
    gpio_reset_pin(_in1);
    gpio_reset_pin(_in2);
    gpio_reset_pin(_in3);
    gpio_reset_pin(_in4);
    
    gpio_set_direction(_in1, GPIO_MODE_OUTPUT);
    gpio_set_direction(_in2, GPIO_MODE_OUTPUT);
    gpio_set_direction(_in3, GPIO_MODE_OUTPUT);
    gpio_set_direction(_in4, GPIO_MODE_OUTPUT);
    
    // Desliga todos os pinos (igual ao original)
    parar();
    
    ESP_LOGI(TAG, "Motor pronto!");
}

// Função para girar o motor (EXATAMENTE igual ao original)
void StepperMotor::girar(int direcao, int numPassos, int delayMs) {
    for(int i = 0; i < numPassos; i++) {
        // Calcula próximo passo baseado na direção (igual ao original)
        if(direcao > 0) {
            _passoAtual = (_passoAtual + 1) % 4;
        } else {
            _passoAtual = (_passoAtual - 1 + 4) % 4;
        }
        
        // Aplica tensão nos pinos (igual ao original)
        gpio_set_level(_in1, _passos[_passoAtual][0]);
        gpio_set_level(_in2, _passos[_passoAtual][1]);
        gpio_set_level(_in3, _passos[_passoAtual][2]);
        gpio_set_level(_in4, _passos[_passoAtual][3]);
        
        // Aguarda o próximo passo (igual ao original)
        vTaskDelay(pdMS_TO_TICKS(delayMs));
    }
}

// Função auxiliar para girar voltas completas (igual ao original)
void StepperMotor::girarVoltas(int direcao, int numVoltas, int velocidadeMs) {
    girar(direcao, numVoltas * PASSOS_POR_VOLTA, velocidadeMs);
}

// Função para parar o motor (desliga tudo)
void StepperMotor::parar() {
    gpio_set_level(_in1, 0);
    gpio_set_level(_in2, 0);
    gpio_set_level(_in3, 0);
    gpio_set_level(_in4, 0);
}