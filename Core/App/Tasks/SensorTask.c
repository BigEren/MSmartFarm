//
// Created by agiao on 2026/6/15.
//

/**
 * @file SensorTask.c
 * @brief 传感器采集与报警检测任务
 *
 * 本任务负责：
 * 1. 初始化所有传感器（AHT20温湿度、土壤湿度、光照、降雨量）
 * 2. 定期读取传感器数据并更新全局状态
 * 3. 检查环境参数是否超出安全范围
 * 4. 当检测到异常时，发送报警消息到BLE队列并启动蜂鸣器
 *
 * 任务优先级：osPriorityNormal
 * 任务周期：1000ms（1秒）
 */

#include "aht20/aht20.h"
#include "cmsis_os2.h"
#include "freertos.h"
#include "global/farmState.h"
#include "light/light.h"
#include "main.h"
#include "rain/rain.h"
#include "soil_moisture/soil_moisture.h"
#include "pump/pump.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "utils.h"
#include "BeepTimer.h"
#include "adc.h"

/**
 * @brief 发送浮点数类型的报警消息
 *
 * 分配内存创建JSON格式的报警消息，并通过队列发送给BLETask
 * 消息格式：{"type":"warning", "reason":"报警原因", "value":数值}
 *
 * @param reason 报警原因字符串（如"temperature_high"）
 * @param value 报警时的数值（浮点数）
 *
 * @note 使用pvPortMalloc分配内存，BLETask负责释放
 */
static void SendWarningFloat(const char *reason, float value) {
    // FreeRTOS Malloc
    char *msg = pvPortMalloc( sizeof( char ) * 100 );
    if ( msg == NULL ) {
        return;
    }

    // 将浮点数转化成整数小数
    int minInt, minDec;
    floatToIntDec(value, &minInt, &minDec);
    // 格式化JSON消息
    snprintf( msg, 100, "{\"type\":\"warning\", \"reason\":\"%s\", \"value\":%d.%d}", reason, minInt, minDec);
    // put queue
    osMessageQueuePut(BLEQueueHandle, &msg, 0, 0 );
}

/**
 * @brief 发送整数类型的报警消息
 *
 * 分配内存创建JSON格式的报警消息，并通过队列发送给BLETask
 * 消息格式：{"type":"warning", "reason":"报警原因", "value":数值}
 *
 * @param reason 报警原因字符串（如"soil_moisture_low"）
 * @param value 报警时的数值（整数）
 *
 * @note 使用pvPortMalloc分配内存，BLETask负责释放
 */
static void SendWarningInt(const char *reason, int value) {
    char *msg = pvPortMalloc( sizeof( char ) * 100 );
    if ( msg == NULL ) {
        return;
    }
    // 格式化JSON消息
    snprintf( msg, 100, "{\"type\":\"warning\", \"reason\":\"%s\", \"value\":%d}", reason, value);
    // put queue
    osMessageQueuePut(BLEQueueHandle, &msg, 0, 0 );
}

/**
 * @brief 检查浮点数是否在安全范围内
 *
 * 如果值超出范围，发送相应的报警消息
 *
 * @param value 要检查的浮点数值
 * @param min 最小值阈值
 * @param max 最大值阈值
 * @param minReason 低于最小值时的报警原因字符串
 * @param maxReason 高于最大值时的报警原因字符串
 * @return 返回1表示有报警，返回0表示正常
 */
static uint8_t CheckRangeFloat(float value, float min, float max, const char *minReason, const char *maxReason) {
    uint8_t warning = 0;

    // < min
    if ( value < min ) {
        SendWarningFloat(minReason, value);
        warning = 1;
    }
    if ( value > max ) {
        SendWarningFloat(maxReason, value);
        warning = 1;
    }
    return warning;
}

/**
 * @brief 检查整数是否在安全范围内
 *
 * 如果值超出范围，发送相应的报警消息
 *
 * @param value 要检查的整数数值
 * @param min 最小值阈值
 * @param max 最大值阈值
 * @param minReason 低于最小值时的报警原因字符串
 * @param maxReason 高于最大值时的报警原因字符串
 * @return 返回1表示有报警，返回0表示正常
 */
static uint8_t CheckRangeInt(int value, int min, int max, const char *minReason, const char *maxReason) {
    uint8_t warning = 0;

    // < min
    if ( value < min ) {
        SendWarningInt(minReason, value);
        warning = 1;
    }
    if ( value > max ) {
        SendWarningInt(maxReason, value);
        warning = 1;
    }
    return warning;
}

/**
 * @brief 传感器任务主函数
 *
 * 任务执行流程
 * 1. 初始化环境安全阈值
 * 2. 初始化所有传感器
 * 3. 进入主循环
 *    - 读取所有传感器数据
 *    - 更新全局状态变量
 *    - 检查是否超出安全范围
 *    - 如有异常，发送警报并启动蜂鸣器
 *    - 延时一秒后进行下一个循环
 *
 * @param argument 任务参数（未使用）
 *
 * @note
 * - 使用i2cMutex互斥锁保护I2C1总线，因为OLED和AHT20共享I2C1
 * - 任务周期为1s，保证数据更新及时且不会过于频繁
 */
void StartSensorTask(void *argument) {
    // 1;
    EnvSafeRange_Init();

    // 2;
    // 初始化AHT20温湿度传感器
    osMutexAcquire(i2c1MutexHandle, osWaitForever);
    AHT20_Init();
    osMutexRelease(i2c1MutexHandle);

    // 初始化其他传感器（ADC）
    ADC_Scan_Start_DMA();

    // 主循环：定期采集传感器数据并检测报警
    for (;;) {
        // 读取AHT20，需要互斥锁
        osMutexAcquire(i2c1MutexHandle, osWaitForever);
        AHT20_Read(&farmState.temperature, &farmState.humidity);
        osMutexRelease(i2c1MutexHandle);

        // 读取ADC
        farmState.rainGauge = Rain_Get_Value();
        farmState.soilMoisture = Soil_Moisture_Get();
        farmState.lightIntensity = Light_Get();

        // 记录历史数据
        uint16_t tempX10 = farmState.temperature * 10;
        uint16_t humX10 = farmState.humidity * 10;
        tempHist[histWritePtr] = tempX10;
        humHist[histWritePtr] = humX10;
        histWritePtr++;
        if (histWritePtr >= HIST_POINT_NUM) {
            histWritePtr = 0;
        }

        // 根据土壤湿度自动控制水泵
        // 当土壤湿度低于阈值，打开，反之关闭
        if (farmState.soilMoisture < farmSafeRange.minSoilMoisture) {
            PumpOn();
            farmState.waterPumpState = 1;
        } else {
            PumpOff();
            farmState.waterPumpState = 0;
        }

        // 检查环境参数是否在安全范围内，累计报警标志
        uint8_t warning = 0;
        warning += CheckRangeFloat(farmState.temperature, farmSafeRange.minTemperature,
            farmSafeRange.maxTemperature, "temperature_low", "temperature_high");
        warning += CheckRangeFloat(farmState.humidity, farmSafeRange.minHumidity,
            farmSafeRange.maxHumidity, "humidity_low","humidity_high");

        // 降雨量只有上限检查
        if (farmState.rainGauge > farmSafeRange.maxRainGauge) {
            warning += 1;
            SendWarningFloat("rain_gauge_high", farmSafeRange.maxRainGauge);
        }

        warning += CheckRangeInt(farmState.soilMoisture, farmSafeRange.minSoilMoisture,
            farmSafeRange.maxSoilMoisture, "soil_moisture_low", "soil_moisture_high");
        warning += CheckRangeInt(farmState.lightIntensity, farmSafeRange.minLightIntensity,
            farmSafeRange.maxLightIntensity, "light_intensity_low", "light_intensity_high");

        // 有报警就启动蜂鸣器
        if (warning > 0) {
            Beep_on();
        } else {
            Beep_off();
        }
        osDelay(1000);
    }
}