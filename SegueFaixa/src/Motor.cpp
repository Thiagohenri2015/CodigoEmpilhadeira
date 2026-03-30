#include "Motor.h"
#include <string.h>  // para memset (se preferir usar)

Motor::Motor(gpio_num_t ia, gpio_num_t ib, ledc_channel_t chA, ledc_channel_t chB)
    : IA(ia), IB(ib), chIA(chA), chIB(chB) {
    initPWM();
}

void Motor::initPWM() {
    // Configuração base do timer PWM (zera todos os campos antes)
    ledc_timer_config_t timer = {};
    timer.speed_mode       = LEDC_LOW_SPEED_MODE;
    timer.duty_resolution  = LEDC_TIMER_8_BIT; // 0–255
    timer.timer_num        = LEDC_TIMER_0;
    timer.freq_hz          = 5000;             // 5 KHz
    timer.clk_cfg          = LEDC_AUTO_CLK;
    ledc_timer_config(&timer);

    // Canal IA
    ledc_channel_config_t channelIA = {};
    channelIA.gpio_num   = IA;
    channelIA.speed_mode = LEDC_LOW_SPEED_MODE;
    channelIA.channel    = chIA;
    channelIA.intr_type  = LEDC_INTR_DISABLE;
    channelIA.timer_sel  = LEDC_TIMER_0;
    channelIA.duty       = 0;
    channelIA.hpoint     = 0;
    ledc_channel_config(&channelIA);

    // Canal IB
    ledc_channel_config_t channelIB = {};
    channelIB.gpio_num   = IB;
    channelIB.speed_mode = LEDC_LOW_SPEED_MODE;
    channelIB.channel    = chIB;
    channelIB.intr_type  = LEDC_INTR_DISABLE;
    channelIB.timer_sel  = LEDC_TIMER_0;
    channelIB.duty       = 0;
    channelIB.hpoint     = 0;
    ledc_channel_config(&channelIB);
}

// CORREÇÃO: Invertendo a lógica do frente()
void Motor::frente(uint32_t velocidade) {
    // TROCA: Agora ativa IB em vez de IA
    ledc_set_duty(LEDC_LOW_SPEED_MODE, chIA, 0);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, chIA);

    ledc_set_duty(LEDC_LOW_SPEED_MODE, chIB, velocidade);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, chIB);
}

// CORREÇÃO: Invertendo a lógica do re()
void Motor::re(uint32_t velocidade) {
    // TROCA: Agora ativa IA em vez de IB
    ledc_set_duty(LEDC_LOW_SPEED_MODE, chIA, velocidade);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, chIA);

    ledc_set_duty(LEDC_LOW_SPEED_MODE, chIB, 0);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, chIB);
}

void Motor::parar() {
    ledc_set_duty(LEDC_LOW_SPEED_MODE, chIA, 0);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, chIA);

    ledc_set_duty(LEDC_LOW_SPEED_MODE, chIB, 0);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, chIB);
}