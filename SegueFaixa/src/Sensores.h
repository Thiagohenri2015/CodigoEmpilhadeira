#pragma once
#include "driver/adc.h"
#include "esp_adc/adc_oneshot.h"

class Sensores {
private:
    adc_oneshot_unit_handle_t adc1_handle;
    adc_oneshot_chan_cfg_t config;
    
    adc_channel_t canalEsquerdo; // GPIO 32
    adc_channel_t canalDireito;  // GPIO 33

public:
    Sensores();
    ~Sensores();
    
    int lerEsquerdo();
    int lerDireito();
    
    // Métodos para verificação de linha
    bool esquerdoNaLinha(int limiar = 2000);
    bool direitoNaLinha(int limiar = 2000);
};