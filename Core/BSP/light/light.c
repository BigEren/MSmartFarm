#include "light.h"
#include "adc.h"
#include <math.h>

uint16_t Light_Get(void) {
    uint16_t adc_val;                               // 用于返回湿度
    adc_val = ADC_Get_Val(ADC_CH_LIGHT);
    if (adc_val >= 4095) adc_val = 4095;

    // 转换亮度
    const float adc_max = 4095.0f;
    float ratio = (adc_max - adc_val) / (float)adc_val;
    float lux = powf(8.8334f * ratio, 1.25f);
    return lux;
}