#include "farmState.h"

// 定义全局变量
FarmState farmState;
FarmSafeRange farmSafeRange;

uint16_t tempHist[HIST_POINT_NUM] = {0};
uint16_t humHist[HIST_POINT_NUM] = {0};
uint8_t histWritePtr = 0;

/**
 * @brief
 *
 * init函数设置安全范围初始值，系统启动时调用一次，理解为开机初始化
 * 这些数值适用于大多是农作物的生长环境
 *
 * 默认值说明
 * - 温度范围：15-30℃（适合大多数温室作物）
 * - 湿度范围：20-70%（避免过干或过湿）
 * - 土壤湿度：20-80（保持适宜的土壤水分）
 * - 光照强度：30-800 lx（适合大多数植物）
 * - 最大降雨量：80%（超过此值触发报警）
 */
void EnvSafeRange_Init() {
    // 温度：15-30摄氏度
    farmSafeRange.minTemperature = 15;
    farmSafeRange.maxTemperature = 30;

    // 湿度：20-70%
    farmSafeRange.minHumidity = 20;
    farmSafeRange.maxHumidity = 70;

    // 土壤湿度：20-80%
    farmSafeRange.minSoilMoisture = 20;
    farmSafeRange.maxSoilMoisture = 80;

    // 光照强度：30-800 lx
    farmSafeRange.minLightIntensity = 30;
    farmSafeRange.maxLightIntensity = 800;

    // 最大降雨量：80%
    farmSafeRange.maxRainGauge = 80;
}