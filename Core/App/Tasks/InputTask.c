/**
 * @file InputTask.c
 * @brief 用户输入处理任务
 *
 * 本任务负责
 * 1. 检测按键输入（key1、key3）
 * 2. 检测旋钮旋转方向
 * 3. 根据输入控制页面切换和阈值编辑
 *
 * 任务优先级：osPriorityHigh（高优先级，保证用户输入响应及时）
 * 任务周期：10ms（快速响应）
 *
 * 用户交互逻辑：
 * - key1：切换页面（首页 <-> 阈值设置）
 * - key3：在阈值设置页，切换浏览/编辑模式
 * - 旋钮左旋/右旋：
 * - 浏览模式：切换选中的阈值项
 * - 编辑模式：减小/增大当前选中项的值
 */
#include "cmsis_os2.h"
#include "global/farmState.h"
#include "global/screen.h"
#include "key/key.h"
#include "knob/knob.h"
#include <stdint.h>

/**
 * @brief 编辑阈值数值
 *
 * 根据索引值和旋钮方向修改对应的阈值
 * 修改时会进行边界检查，确保：
 * - 最小值不会超过最大值
 * - 最大值不小于最小值
 * - 数值在合理范围内
 *
 * @param index 要编辑的阈值项索引
 * @param direction 修改方向：-1表示减小，1表示增大
 *
 * @note
 * - 浮点类型（温湿度）每次调整0.1
 * - 整数类型（土壤湿度、光照、降雨量）每次调整1
 */
void EditRangeValue(RangeEditIndex index, int8_t direction) {
    switch (index) {
        case RANGE_EDIT_TEMPERATURE_MIN:
            if (farmSafeRange.minTemperature + 0.1 * direction < farmSafeRange.maxTemperature) {
                farmSafeRange.minTemperature += 0.1 * direction;
            }
            break;
        case RANGE_EDIT_TEMPERATURE_MAX:
            if (farmSafeRange.maxTemperature + 0.1 * direction > farmSafeRange.minTemperature) {
                farmSafeRange.maxTemperature += 0.1 * direction;
            }
            break;
        case RANGE_EDIT_HUMIDITY_MIN:
            if (farmSafeRange.minHumidity + 0.1 * direction < farmSafeRange.maxHumidity) {
                farmSafeRange.minHumidity += 0.1 * direction;
            }
            break;
        case RANGE_EDIT_HUMIDITY_MAX:
            if (farmSafeRange.maxHumidity + 0.1 * direction > farmSafeRange.minHumidity) {
                farmSafeRange.maxHumidity += 0.1 * direction;
            }
            break;
        case RANGE_EDIT_RAIN_GAUGE_MAX:
            // 每次调整1%，0-100%
            if (farmSafeRange.maxRainGauge + direction > 0 && farmSafeRange.maxRainGauge + direction < 100) {
                farmSafeRange.maxRainGauge += direction;
            }
            break;
        case RANGE_EDIT_SOIL_MOISTURE_MIN:
            if (farmSafeRange.minSoilMoisture + direction < farmSafeRange.maxSoilMoisture
                && farmSafeRange.minSoilMoisture + direction > 0) {
                farmSafeRange.minSoilMoisture += direction;
            }
            break;
        case RANGE_EDIT_SOIL_MOISTURE_MAX:
            if (farmSafeRange.maxSoilMoisture + direction < 100 &&
                farmSafeRange.maxSoilMoisture + direction > farmSafeRange.minSoilMoisture) {
                farmSafeRange.maxSoilMoisture += direction;
            }
            break;
        case RANGE_EDIT_LIGHT_INTENSITY_MIN:
            if (farmSafeRange.minLightIntensity + direction < farmSafeRange.maxLightIntensity
                && farmSafeRange.minLightIntensity + direction > 0) {
                farmSafeRange.minLightIntensity += direction;
                }
            break;
        case RANGE_EDIT_LIGHT_INTENSITY_MAX:
            if (farmSafeRange.maxLightIntensity + direction < 10000 &&
                farmSafeRange.maxLightIntensity + direction > farmSafeRange.minLightIntensity) {
                farmSafeRange.maxLightIntensity += direction;
                }
            break;

        default:
            break;
    }
}

void calendarToggle() {
    if (calendarState == CalendarState_Normal) {
        farmState.settingTime = *KK_RTC_GetTime();
        settingState = Year;
        calendarState = CalendarState_Setting;
    } else if (calendarState == CalendarState_Setting) {
        if (settingState == Second) {
            KK_RTC_SetTime(&farmState.settingTime);
            calendarState = CalendarState_Normal;
        }else {
            settingState++;
        }
    }
}

/**
 * @brief 万年历输入函数
 *
 * 旋钮选择和调整
 * 按下KEY2切换编辑和浏览
 */
void onKnobForward() {
    switch (settingState) {
        case Year:
            farmState.settingTime.tm_year++;
            break;
        case Month:
            farmState.settingTime.tm_mon = (farmState.settingTime.tm_mon + 1) % 12;
            break;
        case Day:
            farmState.settingTime.tm_mday = 1 + ((farmState.settingTime.tm_mday - 1) + 1) % getDay(farmState.settingTime.tm_mon, farmState.settingTime.tm_year + 1900);
            break;
        case Hour:
            farmState.settingTime.tm_hour = (farmState.settingTime.tm_hour + 1) % 24;
            break;
        case Minute:
            farmState.settingTime.tm_min = (farmState.settingTime.tm_min + 1) % 60;
            break;
        case Second:
            farmState.settingTime.tm_sec = (farmState.settingTime.tm_sec + 1) % 60;
            break;
        default:
            break;
    }
}

void onKnobBackward() {
    switch (settingState) {
        case Year:
            farmState.settingTime.tm_year--;
            break;
        case Month:
            farmState.settingTime.tm_mon = (farmState.settingTime.tm_mon - 1 + 12) % 12;
            break;
        case Day:
            farmState.settingTime.tm_mday = 1 + ((farmState.settingTime.tm_mday - 1) + (-1 + getDay(farmState.settingTime.tm_mon, farmState.settingTime.tm_year + 1900))) % getDay(farmState.settingTime.tm_mon, farmState.settingTime.tm_year + 1900);
            break;
        case Hour:
            farmState.settingTime.tm_hour = (farmState.settingTime.tm_hour - 1 + 24) % 24;
            break;
        case Minute:
            farmState.settingTime.tm_min = (farmState.settingTime.tm_min - 1 + 60) % 60;
            break;
        case Second:
            farmState.settingTime.tm_sec = (farmState.settingTime.tm_sec - 1 + 60) % 60;
            break;
        default:
            break;
    }
}


/**
 * @brief 输入主函数
 *
 */
void StartInputTask(void *argument) {
    // 旋钮初始化
    Knob_Init();

    // 主循环：检测用户输入
    for (;;) {
        // 检测KEY1按下：切换页面
        if (isKey1_Pressed()) {
            ScreenPage_NextPage();
        }

        // 在阈值界面，处理阈值编辑的输入
        if (pageIndex == PAGE_RANGE) {
            // key3切换浏览和编辑模式
            if (isKey3_Pressed()) {
                RangeEditState_Toggle();
            }

            // 检测旋钮方向
            KnobDirection direction = Knob_IsRotating();
            if (rangeEditState == RANGE_EDIT_STATE_NORMAL) {
                // 浏览模式的dir用来选择阈值
                if (direction == KNOB_DIR_LEFT) {
                    RangeEditIndex_Prev();
                } else if (direction == KNOB_DIR_RIGHT) {
                    RangeEditIndex_Next();
                }
            } else if (rangeEditState == RANGE_EDIT_STATE_EDITING) {
                if (direction == KNOB_DIR_LEFT) {
                    EditRangeValue(rangeEditIndex, -1);
                } else if (direction == KNOB_DIR_RIGHT) {
                    EditRangeValue(rangeEditIndex, 1);
                }
            }
        }
        if (pageIndex == PAGE_TIME) {
            // 检测旋钮方向
            KnobDirection direction = Knob_IsRotating();
            if (calendarState == CalendarState_Normal) {
                if (isKey3_Pressed())
                {
                    farmState.settingTime = *KK_RTC_GetTime();
                    settingState = Year;
                    calendarState = CalendarState_Setting;
                }
            } else if (calendarState == CalendarState_Setting) {
                if (isKey3_Pressed())
                {
                    if (settingState == Second) {
                        KK_RTC_SetTime(&farmState.settingTime);
                        calendarState = CalendarState_Normal;
                    }else {
                        settingState++;
                    }
                }
                if (direction == KNOB_DIR_LEFT) {
                    onKnobBackward();
                } else if (direction == KNOB_DIR_RIGHT) {
                    onKnobForward();
                }
            }
        }
        osDelay(10);
    }
}