#include "rain.h"
#include "adc.h"

/**
 * 获得雨的大小
 * 此值仅是雨水打在传感器上，导致传感器电阻减小
 * 随后测量到的传感器的电压值
 * 仅能相对地展示降雨大小，无法精确地表示降雨量
 * @return 0~100的降雨量，0表示无雨，100表示大雨
 */

uint16_t Rain_Get_Value(void) {
    uint16_t adc_val;                               // 用于返回湿度
    adc_val = ADC_Get_Val(ADC_CH_RAIN);
    if (adc_val > 4000) adc_val = 4000;

    // 转换亮度
    return 100 - adc_val / 40;
}
