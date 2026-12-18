/**
 * @file ScreenTask.c
 * @brief OLED屏幕显示任务
 *
 * 本任务负责
 * 1. 初始化OLED显示屏
 * 2. 根据当前页面索引渲染相应的界面
 * 3. 定期刷新显示内容
 *
 * 任务优先级：osPriorityBelowNormal5（低优先级，不影响实时性要求高的任务）
 * 任务周期：10ms（保证显示流畅）
 *
 * 显示页面：
 * - 首页（PAGE_HOME）：显示当前环境状态数据
 * - 阈值设置页（PAGE_RANGE）：显示和编辑报警阈值
 *
 * @note 使用i2c1Mutex互斥锁保护I2C1总线
 */

#include "oled/font.h"
#include "oled/oled.h"
#include "cmsis_os.h"
#include "global/farmState.h"
#include "global/screen.h"
#include "main.h"
#include "utils.h"
#include <stdio.h>
#include <string.h>

/**
 * @brief 计算句中文字开始的x坐标
 *
 * 根据字符串长度和字体宽度，计算使文字在指定X坐标居中的起始X坐标
 *
 * @param str 要显示的字符串
 * @param x 居中的目标x坐标（屏幕中心点）
 * @param width 单个字符的宽度（像素）
 * @return 返回起始的x坐标
 */
uint8_t getCenterdx(const char *str, uint8_t x, uint8_t width) {
  const uint8_t len = strlen(str);
    return x - (len * width) / 2;
}

/**
 * @brief 渲染首页界面
 *
 * 显示当前环境状态数据，包括：
 * - 标题栏："Smart Farm"
 * - 第一行：温度、湿度、光照强度
 * - 第二行：土壤湿度、降雨量、水泵状态
 *
 * 布局说明：
 * - 屏幕尺寸：128x64像素
 * - 使用12x12字体显示中文标签和数值
 * - 数值居中显示在对应区域
 */
void renderHomePage() {
    char msg[16];
    uint8_t x;

    // 显示标题栏（反色）
    OLED_PrintASCIIString(30, 0, " Smart Farm ", &afont12x6, OLED_COLOR_REVERSED);

    // 第一行：温度、湿度、光照强度
    // 温度
    OLED_PrintString(9, 14, "温度", &font12x12, OLED_COLOR_NORMAL);
    int minInt, minDec;
    floatToIntDec(farmState.temperature, &minInt, &minDec);
    sprintf(msg, "%d.%d", minInt, minDec);
    x = getCenterdx(msg, 21, 6);    // 计算居中位置（21是温度区域中心X坐标）
    sprintf(msg, "%d.%d℃", minInt, minDec);
    x = x - 6;
    OLED_PrintString(x, 26, msg, &font12x12, OLED_COLOR_NORMAL);

    // 湿度
    OLED_PrintString(52, 14, "湿度", &font12x12, OLED_COLOR_NORMAL);
    floatToIntDec(farmState.humidity, &minInt, &minDec);
    sprintf(msg, "%d.%d%%", minInt, minDec);
    x = getCenterdx(msg, 64, 6);    // 计算居中位置（64是湿度区域中心X坐标）
    OLED_PrintString(x, 26, msg, &font12x12, OLED_COLOR_NORMAL);

    // 光照
    OLED_PrintString(95, 14, "光照", &font12x12, OLED_COLOR_NORMAL);
    floatToIntDec(farmState.lightIntensity, &minInt, &minDec);
    sprintf(msg, "%d.%dlx", minInt, minDec);
    x = getCenterdx(msg, 107, 6);    // 计算居中位置（107是光照区域中心X坐标）
    OLED_PrintString(x, 26, msg, &font12x12, OLED_COLOR_NORMAL);

    // 第二行：土壤湿度、降雨量、水泵状态
    // 土壤湿度显示
    OLED_PrintString(9, 41, "土壤", &font12x12, OLED_COLOR_NORMAL);
    sprintf(msg, "%d%%", farmState.soilMoisture);
    x = getCenterdx(msg, 21, 6);
    OLED_PrintString(x, 52, msg, &font12x12, OLED_COLOR_NORMAL);

    // 降雨量显示
    OLED_PrintString(52, 41, "降雨", &font12x12, OLED_COLOR_NORMAL);
    sprintf(msg, "%d%%", farmState.rainGauge);
    x = getCenterdx(msg, 64, 6);
    OLED_PrintString(x, 52, msg, &font12x12, OLED_COLOR_NORMAL);

    // 水泵状态显示
    OLED_PrintString(95, 41, "水泵", &font12x12, OLED_COLOR_NORMAL);
    if (farmState.waterPumpState) {
        OLED_PrintString(101, 52, "开", &font12x12, OLED_COLOR_NORMAL);
    } else {
        OLED_PrintString(101, 52, "关", &font12x12, OLED_COLOR_NORMAL);
    }
}

#define RANGE_LINE_HEIGHT 12        // 每行文字的高度
#define RANGE_TEMPERATURE_Y 14      // 温度行的y
#define RANGE_TEMPERATURE_LINT_Y (RANGE_TEMPERATURE_Y + RANGE_LINE_HEIGHT - 1)  // 温度行下划线的y
#define RANGE_HUMIDITY_Y (RANGE_TEMPERATURE_Y + RANGE_LINE_HEIGHT + 5)  // 湿度行y
#define RANGE_HUMIDITY_LINE_Y (RANGE_HUMIDITY_Y + RANGE_LINE_HEIGHT - 1)    // 湿度下划y
#define RANGE_LIGHT_INTENSITY_Y (RANGE_HUMIDITY_Y + RANGE_LINE_HEIGHT + 5)
#define RANGE_LIGHT_INTENSITY_LINE_Y (RANGE_LIGHT_INTENSITY_Y + RANGE_LINE_HEIGHT - 1)
#define RANGE_SOIL_MOISTURE_Y RANGE_TEMPERATURE_Y   //
#define RANGE_SOIL_MOISTURE_LINE_Y (RANGE_SOIL_MOISTURE_Y + RANGE_LINE_HEIGHT - 1)  //
#define RANGE_RAIN_GAUGE_Y (RANGE_SOIL_MOISTURE_Y + RANGE_LINE_HEIGHT + 5)  //
#define RANGE_RAIN_GAUGE_LINE_Y (RANGE_RAIN_GAUGE_Y + RANGE_LINE_HEIGHT - 1)    //

/**
 * @brief 渲染阈值设置界面
 *
 * 显示所有报警阈值，支持两页显示：
 * - 第一页：温度、湿度、光照强度的阈值
 * - 第二页：土壤湿度、降雨量的阈值
 *
 * 显示逻辑：
 * - 显示格式：最小值 < 参数名 < 最大值
 * - 当前选中的阈值项会显示下划线
 * - 编辑模式下，下划线会闪烁（每10次刷新切换一次）
 * - 浏览模式下，下划线固定显示
 *
 * @note 使用静态变量flashCount实现下划线闪烁效果
 */

void showCursor(uint8_t underlineX1, uint8_t underlineY1, uint8_t underlineX2, uint8_t underlineY2) {
    // 绘制下划线
    static uint8_t flashCount = 0;  // 闪烁计数器
    if (rangeEditState == RANGE_EDIT_STATE_EDITING) {
        flashCount = (flashCount + 1) % 10;
        if (flashCount < 5) {
            OLED_DrawLine(underlineX1, underlineY1, underlineX2, underlineY2, OLED_COLOR_NORMAL);
        }
    } else {
        OLED_DrawLine(underlineX1, underlineY1, underlineX2, underlineY2, OLED_COLOR_NORMAL);
    }
}

void renderRangePage() {
    uint8_t x;
    char msg[50];
    uint8_t msgLength;
    uint8_t underlineX = 0;
    uint8_t underlineY = 0;
    uint8_t underlineLen = 0;

    if (rangeEditIndex <= RANGE_EDIT_LIGHT_INTENSITY_MAX) {
        // 第一页：显示温度、湿度、光照强度的阈值
        OLED_PrintString(25, 0, "报警阈值(1/2)", &font12x12, OLED_COLOR_REVERSED);
        // 显示温度阈值范围
        int minInt, minDec, maxInt, maxDec;
        floatToIntDec(farmSafeRange.minTemperature, &minInt, &minDec);
        floatToIntDec(farmSafeRange.maxTemperature, &maxInt, &maxDec);
        sprintf(msg, "%d.%d < 温度 < %d.%d", minInt, minDec, maxInt, maxDec);
        msgLength = (strlen(msg) - 2) * 6;
        x = 64 - msgLength / 2;
        OLED_PrintString(x, RANGE_TEMPERATURE_Y, msg, &font12x12, OLED_COLOR_NORMAL);

        // 如果选中最小，计算下划线位置
        if (rangeEditIndex == RANGE_EDIT_TEMPERATURE_MIN) {
            sprintf(msg, "%d.%d", minInt, minDec);
            uint8_t valueLen = strlen(msg);
            underlineX = x;
            underlineLen = valueLen * 6;
            underlineY = RANGE_TEMPERATURE_LINT_Y;
        }
        else if (rangeEditIndex == RANGE_EDIT_TEMPERATURE_MAX) {
            sprintf(msg, "%d.%d", maxInt, maxDec);
            uint8_t valueLen = strlen(msg);
            underlineX = x + msgLength - valueLen * 6;
            underlineLen = valueLen * 6;
            underlineY = RANGE_TEMPERATURE_LINT_Y;
        }

        // 湿度也干了
        floatToIntDec(farmSafeRange.minHumidity, &minInt, &minDec);
        floatToIntDec(farmSafeRange.maxHumidity, &maxInt, &maxDec);
        sprintf(msg, "%d.%d < 湿度 < %d.%d", minInt, minDec, maxInt, maxDec);
        msgLength = (strlen(msg) - 2) * 6;
        x = 64 - msgLength / 2;
        OLED_PrintString(x, RANGE_HUMIDITY_Y, msg, &font12x12, OLED_COLOR_NORMAL);

        // 如果选中最小，计算下划线位置
        if (rangeEditIndex == RANGE_EDIT_HUMIDITY_MIN) {
            sprintf(msg, "%d.%d", minInt, minDec);
            uint8_t valueLen = strlen(msg);
            underlineX = x;
            underlineLen = valueLen * 6;
            underlineY = RANGE_HUMIDITY_LINE_Y;
        }
        else if (rangeEditIndex == RANGE_EDIT_HUMIDITY_MAX) {
            sprintf(msg, "%d.%d", maxInt, maxDec);
            uint8_t valueLen = strlen(msg);
            underlineX = x + msgLength - valueLen * 6;
            underlineLen = valueLen * 6;
            underlineY = RANGE_HUMIDITY_LINE_Y;
        }

        // 光照也干了?
        sprintf(msg, "%d < 光照 < %d", farmSafeRange.minLightIntensity, farmSafeRange.maxLightIntensity);
        msgLength = (strlen(msg) - 2) * 6;
        x = 64 - msgLength / 2;
        OLED_PrintString(x, RANGE_LIGHT_INTENSITY_Y, msg, &font12x12, OLED_COLOR_NORMAL);

        // 如果选中最小，计算下划线位置
        if (rangeEditIndex == RANGE_EDIT_LIGHT_INTENSITY_MIN) {
            sprintf(msg, "%d", farmSafeRange.minLightIntensity);
            uint8_t valueLen = strlen(msg);
            underlineX = x;
            underlineLen = valueLen * 6;
            underlineY = RANGE_LIGHT_INTENSITY_LINE_Y;
        }
        else if (rangeEditIndex == RANGE_EDIT_LIGHT_INTENSITY_MAX) {
            sprintf(msg, "%d", farmSafeRange.maxLightIntensity);
            uint8_t valueLen = strlen(msg);
            underlineX = x + msgLength - valueLen * 6;
            underlineLen = valueLen * 6;
            underlineY = RANGE_LIGHT_INTENSITY_LINE_Y;
        }
    } else {
        // 第二页：显示土壤湿度、降雨量的阈值
        OLED_PrintString(25, 0, " 报警阈值(2/2) ", &font12x12, OLED_COLOR_REVERSED);
        // 土壤湿度也干了！
        sprintf(msg, "%d < 土壤 < %d", farmSafeRange.minSoilMoisture, farmSafeRange.maxSoilMoisture);
        msgLength = (strlen(msg) - 2) * 6;
        x = 64 - msgLength / 2;
        OLED_PrintString(x, RANGE_SOIL_MOISTURE_Y, msg, &font12x12, OLED_COLOR_NORMAL);

        // 如果选中最小温度，计算下划线位置
        if (rangeEditIndex == RANGE_EDIT_SOIL_MOISTURE_MIN) {
            sprintf(msg, "%d", farmSafeRange.minSoilMoisture);
            uint8_t valueLen = strlen(msg);
            underlineX = x;
            underlineLen = valueLen * 6;
            underlineY = RANGE_SOIL_MOISTURE_LINE_Y;
        }
        else if (rangeEditIndex == RANGE_EDIT_SOIL_MOISTURE_MAX) {
            sprintf(msg, "%d", farmSafeRange.maxSoilMoisture);
            uint8_t valueLen = strlen(msg);
            underlineX = x + msgLength - valueLen * 6;
            underlineLen = valueLen * 6;
            underlineY = RANGE_SOIL_MOISTURE_LINE_Y;
        }

        // 降雨量都干了
        sprintf(msg, "降雨 < %d", farmSafeRange.maxRainGauge);
        msgLength = (strlen(msg) - 2) * 6;
        x = 64 - msgLength / 2;
        OLED_PrintString(x, RANGE_RAIN_GAUGE_Y, msg, &font12x12, OLED_COLOR_NORMAL);
        if (rangeEditIndex == RANGE_EDIT_RAIN_GAUGE_MAX) {
            sprintf(msg, "%d", farmSafeRange.maxRainGauge);
            uint8_t valueLen = strlen(msg);
            underlineX = x + msgLength - valueLen * 6;
            underlineLen = valueLen * 6;
            underlineY = RANGE_RAIN_GAUGE_LINE_Y;
        }
    }
    showCursor(underlineX, underlineY, underlineX + underlineLen, underlineY);
}

/**
 * @brief 渲染开机动画
 *
 * 阶段一：30帧循环序列动画
 * 阶段二：文字渐显
 * 阶段三：加载进度条
 * 全程双缓冲互斥锁
 */
void renderBootAnim(void) {
    // const uint16_t frame_delay = 40;    // 帧间隔
    // const uint8_t loop_times = 2;       // 循环播放两次
    //
    // // stage one
    // for (uint8_t loop = 0; loop < loop_times; loop++) {
    //     for (uint8_t f = 0; f < BOOT_FRAME_CNT; f++) {
    //         OLED_NewFrame();
    //         // 绘制当前全屏画面
    //         OLED_DrawImage(32, 0, &boot_frames[f], OLED_COLOR_NORMAL);
    //
    //         osMutexAcquire(i2c1MutexHandle, osWaitForever);
    //         OLED_ShowFrame();
    //         osMutexRelease(i2c1MutexHandle);
    //         osDelay(frame_delay);
    //     }
    // }

    for (uint8_t p = 0; p <= 92; p++) {
        OLED_NewFrame();
        OLED_DrawImage(56, 5, &SFImg, OLED_COLOR_NORMAL);
        OLED_PrintString(16, 23, "智慧农场监测终端", &font12x12, OLED_COLOR_NORMAL);
        OLED_DrawRectangle(18, 56, 92, 10, OLED_COLOR_NORMAL);
        OLED_PrintString(25, 40,"外设初始化...", &font12x12, OLED_COLOR_NORMAL);
        OLED_DrawFilledRectangle(19, 57, p, 8, OLED_COLOR_NORMAL);
        osMutexAcquire(i2c1MutexHandle, osWaitForever);
        OLED_ShowFrame();
        osMutexRelease(i2c1MutexHandle);
        osDelay(35);
    }
    osDelay(600);
}

/**
 * @brief 渲染历史曲线
 *
 * 清空全屏缓冲区，绘制页面标题、边框；
 * 计算横向步长：屏幕宽 128 像素均分 32 个点，每点间隔 128 / HIST_POINT_NUM；
 * 定义数值区间：温度 0~600 (0.0~60.0℃)、湿度 0~1000 (0.0~100.0%)；
 * 数值转像素公式：
 * 像素Y = 绘图底部Y - ((当前值 - 最小值) * 绘图高度 / 数值总区间)
 * 数值越大，Y 坐标越靠上，符合图表习惯；
 * 遍历全部缓存点，依次计算 XY，相邻两点调用OLED_DrawLine连线；
 * 绘制图例区分温 / 湿度曲线（正常色 / 反色区分）。
 */
void drawSingleCurve(uint16_t *dataBuf, uint16_t valMin, uint16_t valMax, uint8_t topY, uint8_t color) {
    uint8_t pointStep = 128 / HIST_POINT_NUM;
    uint8_t darwHeight = 63 - topY;
    uint16_t valRange = valMax - valMin;

    uint8_t lastX = 0;
    uint8_t lastY = 0;
    for (uint8_t i = 0; i < HIST_POINT_NUM; i++) {
        uint8_t currX = i * pointStep;
        uint16_t currVal = dataBuf[i];
        uint8_t currY = topY + darwHeight - (((currVal - valMin) * darwHeight) / valRange);
        if (i != 0) {
            OLED_DrawLine(lastX, lastY, currX, currY, color);
        }
        lastX = currX;
        lastY = currY;
    }
}

void renderHistPage(void) {
    OLED_NewFrame();
    OLED_PrintString(40, 0, "History", &font12x12, OLED_COLOR_NORMAL);
    OLED_DrawRectangle(0, 16, 127, 46, OLED_COLOR_NORMAL);

    drawSingleCurve(tempHist, 0, 600, 16, OLED_COLOR_NORMAL);
    drawSingleCurve(humHist, 16, 1000, 16, OLED_COLOR_NORMAL);

    // 5. 图例标注
    OLED_PrintString(5, 51, "D-T:温度", &font12x12, OLED_COLOR_NORMAL);
    OLED_PrintString(70, 51, "U-H:湿度", &font12x12, OLED_COLOR_NORMAL);
}

/**
 * @brief 万年历渲染
 *
 */
void showTime() {
    char str[30];
    sprintf(str, "%d-%02d-%02d", farmState.settingTime.tm_year + 1900, farmState.settingTime.tm_mon + 1, farmState.settingTime.tm_mday);
    OLED_PrintASCIIString(24, 0, str, &afont16x8, OLED_COLOR_NORMAL);

    sprintf(str, "%02d:%02d:%02d", farmState.settingTime.tm_hour, farmState.settingTime.tm_min, farmState.settingTime.tm_sec);
    OLED_PrintASCIIString(16, 20, str, &afont24x12, OLED_COLOR_NORMAL);

    char* week = (char*)weeks[farmState.settingTime.tm_wday];
    uint8_t x_weeks = (128 - (strlen(week) * 8)) / 2;
    OLED_PrintASCIIString(x_weeks, 48, week, &afont16x8, OLED_COLOR_NORMAL);
}
void renderCalendarPage(void) {
    OLED_NewFrame();
    if (calendarState == CalendarState_Normal) {
        farmState.settingTime = *KK_RTC_GetTime();
        showTime();
    } else if (calendarState == CalendarState_Setting) {
        showTime();
        CursorPosition Position = cursorPositions[settingState];
        showCursor(Position.x1, Position.y1, Position.x2, Position.y2);
    }

}

/**
 * @brief 屏幕显示任务主函数
 *
 * 任务执行流程
 * 1. 初始化OLED
 * 2. 判断是否执行开机动画（仅上电执行一次）
 * 3. 进入正常页面循环渲染
 *    - new frame
 *    - 根据当前pageIndex渲染页面
 *    - 互斥锁保护I2C发送
 *    - 10ms周期延时
 *
 * @param argument 任务参数（未使用）
 *
 * @note
 * - 使用i2c1Mutex互斥锁保护I2C1总线
 * - 双缓冲机制先绘图再刷新，无闪烁
 */
void StartScreenTask(void *argument) {
    // 静态标志：上电开启开机动画
    static uint8_t bootAnimDone = 0;
    // 进循环前初始化一次OLED即可
    OLED_Init();

    // anim
    if (!bootAnimDone) {
        renderBootAnim();
        bootAnimDone = 1;
    }

    // 主循环
    for (;;) {
        // new frame
        OLED_NewFrame();

        // 根据pageIndex来选择
        switch (pageIndex) {
            case PAGE_HOME:
                renderHomePage();
                break;
            case PAGE_RANGE:
                renderRangePage();
                break;
            case PAGE_HISTORY:
                renderHistPage();
                break;
            case PAGE_TIME:
                renderCalendarPage();
                break;
            default:
                renderHomePage();
                break;
        }

        // 互斥锁保护缓冲区数据写入OLED，保护i2c
        osMutexAcquire(i2c1MutexHandle, osWaitForever);
        OLED_ShowFrame();
        osMutexRelease(i2c1MutexHandle);

        // 延时10ms
        osDelay(10);
    }
}