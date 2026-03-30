#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "Motor.h"
#include "Sensores.h"
#include "StepperMotor.h"

// Pinos do motor DC
#define IA1 GPIO_NUM_18
#define IB1 GPIO_NUM_19
#define IA2 GPIO_NUM_25
#define IB2 GPIO_NUM_26

// Pinos do motor de passo
#define STEP_IN1 GPIO_NUM_4
#define STEP_IN2 GPIO_NUM_16
#define STEP_IN3 GPIO_NUM_17
#define STEP_IN4 GPIO_NUM_21

// Limiares - AJUSTE AQUI!
int limiarEsquerdo = 900;   // Preto > 900
int limiarDireito = 100;     // Preto > 100

// Velocidades ajustáveis
int velNormal = 150;
int velCurva = 180;

// Tags para logs
static const char* TAG = "SEGUE_FAIXA";
static const char* TAG_STEP = "STEPPER";

// Objetos globais
Motor motorEsq(IA1, IB1, LEDC_CHANNEL_0, LEDC_CHANNEL_1);
Motor motorDir(IA2, IB2, LEDC_CHANNEL_2, LEDC_CHANNEL_3);
Sensores sensores;
StepperMotor motorPasso(STEP_IN1, STEP_IN2, STEP_IN3, STEP_IN4);

// Flags de estado
bool executandoAcaoEspecial = false;

// Protótipos das funções
void pararMotoresDC();
void executarAcaoCrossroad();
void girar180Graus();
void mostrarValoresSensores();

#define DELAY_MS(ms) vTaskDelay((ms) / portTICK_PERIOD_MS)

// Função para parar motores DC
void pararMotoresDC() {
    motorEsq.frente(0);
    motorDir.frente(0);
    ESP_LOGI(TAG, "Motores DC PARADOS");
}

// Função para mostrar valores dos sensores
void mostrarValoresSensores() {
    int esq = sensores.lerEsquerdo();
    int dir = sensores.lerDireito();
    printf("E: %4d [%s/%d] | D: %4d [%s/%d]\n",
           esq, (esq > limiarEsquerdo) ? "P" : "B", limiarEsquerdo,
           dir, (dir > limiarDireito) ? "P" : "B", limiarDireito);
}

// Função para girar 180 graus
void girar180Graus() {
    ESP_LOGI(TAG, ">>> GIRANDO 180 GRAUS <<<");
    
    // Gira o carrinho 180 graus (ajuste os valores conforme necessário)
    motorEsq.frente(velCurva);      // Motor esquerdo vai frente
    motorDir.re(velCurva);        // Motor direito vai trás
    DELAY_MS(1500);  // Ajuste este tempo para 180 graus exatos
    
    // Para os motores
    pararMotoresDC();
    DELAY_MS(500);
    
    ESP_LOGI(TAG, "Giro de 180 graus concluído");
}

// Função para executar a ação especial no cruzamento
void executarAcaoCrossroad() {
    executandoAcaoEspecial = true;
    
    ESP_LOGI(TAG, "=== CRUZAMENTO DETECTADO! ===");
    ESP_LOGI(TAG, "Ambos sensores no PRETO");
    mostrarValoresSensores();
    
    // PASSO 1: Parar motores DC
    ESP_LOGI(TAG, "Passo 1: Parando motores DC");
    pararMotoresDC();
    DELAY_MS(1000);
    
    // PASSO 2: Motor de passo - 1 volta frente
    ESP_LOGI(TAG, "Passo 2: Motor de passo - 1 volta FRENTE");
    motorPasso.girar(1, PASSOS_POR_VOLTA, 15);  // 1 volta horário (lenta)
    DELAY_MS(1000);
    
    // PASSO 3: Motor de passo - 1 volta trás
    ESP_LOGI(TAG, "Passo 3: Motor de passo - 1 volta TRÁS");
    motorPasso.girar(-1, PASSOS_POR_VOLTA, 15);  // 1 volta anti-horário
    DELAY_MS(1000);
    
    // PASSO 4: Girar 180 graus
    ESP_LOGI(TAG, "Passo 4: Girando 180 graus");
    girar180Graus();
    DELAY_MS(1000);
    
    ESP_LOGI(TAG, "=== AÇÃO ESPECIAL CONCLUÍDA ===");
    ESP_LOGI(TAG, "Retomando modo segue-faixa...\n");
    
    executandoAcaoEspecial = false;
}

extern "C" void app_main(void) {
    // Inicializações
    ESP_LOGI(TAG, "=== INICIANDO SEGUE FAIXA COM MOTOR DE PASSO ===");
    
    // Mostra valores iniciais dos sensores
    printf("\nValores INICIAIS dos sensores:\n");
    mostrarValoresSensores();
    printf("Limiar ESQ: %d | Limiar DIR: %d\n\n", limiarEsquerdo, limiarDireito);
    
    // Inicializa motor de passo
    motorPasso.init();
    
    DELAY_MS(3000);
    
    // Variáveis para controle
    int contadorPreto = 0;
    const int MIN_PASSOS_PRETO = 3;  // Mínimo de leituras pretas consecutivas para confirmar

    while (1) {
        // Se estiver executando ação especial, não faz nada até terminar
        if (executandoAcaoEspecial) {
            DELAY_MS(100);
            continue;
        }
        
        // Leitura dos sensores
        int esq = sensores.lerEsquerdo();
        int dir = sensores.lerDireito();
        
        bool esqPreto = esq > limiarEsquerdo;
        bool dirPreto = dir > limiarDireito;
        
        // Mostra status a cada 10 iterações (para não poluir o serial)
        static int contadorLog = 0;
        if (++contadorLog >= 10) {
            printf("E: %4d [%s] | D: %4d [%s] | ",
                   esq, esqPreto ? "P" : "B",
                   dir, dirPreto ? "P" : "B");
            contadorLog = 0;
        }
        
        // LÓGICA PRINCIPAL DO SEGUE FAIXA
        if (!esqPreto && !dirPreto) {
            // AMBOS NO BRANCO - SEGUE EM FRENTE
            printf("FRENTE\n");
            motorEsq.frente(velNormal);
            motorDir.frente(velNormal);
            contadorPreto = 0;  // Reseta contador de preto
            
        } else if (esqPreto && !dirPreto) {
            // ESQUERDO NO PRETO - CURVA À ESQUERDA
            printf("ESQUERDA\n");
            motorEsq.frente(velNormal - 50);   // Mais lento ou parado
            motorDir.frente(velCurva);         // Mais rápido
            DELAY_MS(500);  // Tempo para fazer a curva
            contadorPreto = 0;
            
        } else if (!esqPreto && dirPreto) {
            // DIREITO NO PRETO - CURVA À DIREITA
            printf("DIREITA\n");
            motorEsq.frente(velCurva);          // Mais rápido
            motorDir.frente(velNormal - 50);    // Mais lento ou parado
            DELAY_MS(500);  // Tempo para fazer a curva
            contadorPreto = 0;
            
        } else { // AMBOS NO PRETO
            printf("PRETO");
            contadorPreto++;
            
            // Confirma se realmente está no preto (evita leituras falsas)
            if (contadorPreto >= MIN_PASSOS_PRETO) {
                printf(" -> CRUZAMENTO CONFIRMADO!\n");
                // EXECUTA AÇÃO ESPECIAL NO CRUZAMENTO
                executarAcaoCrossroad();
                contadorPreto = 0;  // Reseta contador
            } else {
                printf(" (confirmando %d/%d)\n", contadorPreto, MIN_PASSOS_PRETO);
                // Enquanto confirma, continua andando
                motorEsq.frente(velNormal);
                motorDir.frente(velNormal);
            }
        }
        
        DELAY_MS(50);  // Pequeno delay entre leituras
    }
}