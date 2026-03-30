#include "Sensores.h"

Sensores::Sensores() {
    // CORREÇÃO DEFINITIVA: Configurar corretamente
    canalEsquerdo = ADC_CHANNEL_4; // GPIO 32 = Sensor ESQUERDO
    canalDireito = ADC_CHANNEL_5;  // GPIO 33 = Sensor DIREITO

    // Configuração COMPLETA
    adc_oneshot_unit_init_cfg_t init_config = {
        .unit_id = ADC_UNIT_1,
        .clk_src = ADC_RTC_CLK_SRC_DEFAULT,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    adc_oneshot_new_unit(&init_config, &adc1_handle);

    // Configuração do canal
    adc_oneshot_chan_cfg_t config = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };

    adc_oneshot_config_channel(adc1_handle, canalEsquerdo, &config);
    adc_oneshot_config_channel(adc1_handle, canalDireito, &config);
}

Sensores::~Sensores() {
    adc_oneshot_del_unit(adc1_handle);
}

int Sensores::lerEsquerdo() {
    int valor = 0;
    adc_oneshot_read(adc1_handle, canalEsquerdo, &valor);
    return valor;
}

int Sensores::lerDireito() {
    int valor = 0;
    adc_oneshot_read(adc1_handle, canalDireito, &valor);
    return valor;
}

bool Sensores::esquerdoNaLinha(int limiar) {
    return lerEsquerdo() > limiar;
}

bool Sensores::direitoNaLinha(int limiar) {
    return lerDireito() > limiar;
}