//
// Created by agiao on 2026/6/13.
//

#include "soil_moisture.h"
#include "adc.h"

/**
 * 获得土壤湿度值
 * 此值仅是土壤湿度大时导致传感器电阻减小
 * 随后测量到的传感器的电压值
 * 仅能相对地展示土壤湿度的大小与变化
 * @return 0~100的土壤湿度值
 */
uint16_t Soil_Moisture_Get(void) {
    uint16_t adc_val;                               // 用于返回湿度// 开启ADC2采集
    adc_val = ADC_Get_Val(ADC_CH_SOIL);

    // 数值限幅
    if (adc_val > 4000) adc_val = 4000;

    // 转换湿度
    return 100 - adc_val/ 40;
}

