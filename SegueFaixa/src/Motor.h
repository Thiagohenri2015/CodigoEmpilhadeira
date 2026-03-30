#pragma once
#include "driver/ledc.h"
#include "driver/gpio.h"

class Motor {
public:
    Motor(gpio_num_t ia, gpio_num_t ib, ledc_channel_t chA, ledc_channel_t chB);

    void frente(uint32_t velocidade);   // 0–255
    void re(uint32_t velocidade);       // 0–255
    void parar();

private:
    gpio_num_t IA, IB;
    ledc_channel_t chIA, chIB;
    void initPWM();
};
