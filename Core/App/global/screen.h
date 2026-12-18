//
// Created by agiao on 2026/6/15.
//

#ifndef MSMARTFARM_SCREEN_H
#define MSMARTFARM_SCREEN_H
#include <stdint.h>

/**
 *@file screen.h
 *@brief 屏幕页面和阈值编辑状态管理模块
 *
 * 本模块管理OLED屏幕的页面切换和阈值编辑功能：
 * - 页面索引：控制显示哪个页面（首页/阈值设置页）
 * - 阈值编辑索引：在阈值设置页中选择要编辑的阈值项
 * - 阈值编辑状态：区分浏览模式和编辑模式
 *
 * 这些状态由InputTask根据用户输入更新，由ScreenTask读取用于显示
 */

/**
 *@brief 屏幕页面索引枚举
 *
 * 定义系统支持的页面类型，用于页面切换
 */
typedef enum {
    PAGE_TIME = 0,   // 万年历页
    PAGE_HOME,      // 首页：显示当前环境状态数据
    PAGE_RANGE,     // range设置页：显示和编辑报警阈值
    PAGE_HISTORY,   // 历史曲线页
    PAGE_END,       // 结束标志：用于循环切换
} ScreenPage;

extern ScreenPage pageIndex;    // 当前页面索引

/**
 * @brief 功能函数：切换到下一个页面
 *
 * 循环切换页面：首页 -> range设置页 -> 首页
 * 由InputTask在用户按下KEY1时调用
 */
void ScreenPage_NextPage();

/**
 *@brief 阈值编辑索引枚举
 *
 * 定义所有可编辑的阈值项，用于在阈值设置页中选择要编辑的参数
 * 按显示顺序排序，便于用户通过旋钮切换
 */
typedef enum {
    RANGE_EDIT_TEMPERATURE_MIN = 0,      // 最小温度报警阈值
    RANGE_EDIT_TEMPERATURE_MAX = 1,      // 最大温度报警阈值
    RANGE_EDIT_HUMIDITY_MIN = 2,         // 最小湿度报警阈值
    RANGE_EDIT_HUMIDITY_MAX = 3,         // 最大湿度报警阈值
    RANGE_EDIT_LIGHT_INTENSITY_MIN = 4,  // 最小光照强度报警阈值
    RANGE_EDIT_LIGHT_INTENSITY_MAX = 5,  // 最大光照强度报警阈值
    RANGE_EDIT_SOIL_MOISTURE_MIN = 6,    // 最小土壤湿度报警阈值
    RANGE_EDIT_SOIL_MOISTURE_MAX = 7,    // 最大土壤湿度报警阈值
    RANGE_EDIT_RAIN_GAUGE_MAX = 8,       // 最大降雨量报警阈值
    RANGE_EDIT_END,                      // 结束标志用于循环切换
} RangeEditIndex;

extern RangeEditIndex rangeEditIndex;    // 当前选中的阈值编辑索引

/**
 * @brief 功能函数：切换到下一个阈值编辑项
 *
 * 循环切换：从当前项到下一项，达到末尾时切回第一项
 * 在阈值编辑编辑浏览模式下，由InputTask根据旋钮旋转调用
 */
void RangeEditIndex_Next();

/**
 * @brief 功能函数：切换到上一个阈值编辑项
 *
 * 循环切换：从当前项到上一项，达到第一项时切回末尾
 * 在阈值编辑编辑浏览模式下，由InputTask根据旋钮旋转调用
 */
void RangeEditIndex_Prev();

/**
 *@brief 阈值编辑状态枚举
 *
 * 区分两种模式：
 * - 正常状态：浏览模式，旋钮用于切换选中的阈值项
 * - 编辑状态：编辑模式，旋钮用于修改当前选中项的值
 */
typedef enum {
    RANGE_EDIT_STATE_NORMAL = 0,    // 正常状态：浏览模式
    RANGE_EDIT_STATE_EDITING = 1,   // 编辑状态：编辑模式
} RangeEditState;

extern RangeEditState rangeEditState;   // 当前阈值编辑状态

/**
 * @brief 进入阈值编辑状态
 *
 * 切换到编辑模式，此时旋钮可以修改当前选中阈值项的值
 */
void RangeEditState_EnterEditing();

/**
 * @brief 退出阈值编辑状态
 *
 * 切换回浏览模式，此时旋钮用于切换选中的阈值项
 */
void RangeEditState_QuitEditing();

/**
 * @brief 切换阈值编辑状态
 *
 * 在编辑模式和浏览模式之间切换
 * 由InputTask在用户按下KEY3时调用
 */
void RangeEditState_Toggle();

/**
 * @brief 万年历
 *
 * 定义二维字符串数组存放星期用于显示
 * 定义浏览编辑状态枚举
 * 定义日期枚举
 * 定义Position光标下划线位置结构体
 * 定义位置信息数组
 */
extern const char weeks[7][10];

typedef enum {
    CalendarState_Normal = 0,
    CalendarState_Setting
} CalendarState;

extern CalendarState calendarState;

typedef enum {
    Year = 0, Month, Day, Hour, Minute, Second, End
} SettingState;

extern SettingState settingState;

void CalendarState_Toggle();
void SettingState_Next();
void SettingState_Prev();

typedef struct {
    uint8_t x1; uint8_t y1; uint8_t x2; uint8_t y2;
}CursorPosition;

extern const CursorPosition cursorPositions[6];



uint8_t isLeapYear(int year);

uint8_t getDay(int mon, int year);

#endif //MSMARTFARM_SCREEN_H
