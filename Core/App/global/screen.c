//
// Created by agiao on 2026/6/15.
//

#include "screen.h"

const char weeks[7][10] = {
    "Sunday",     // 0 → 周日
    "Monday",     // 1 → 周一
    "Tuesday",    // 2 → 周二
    "Wednesday",  // 3 → 周三
    "Thursday",   // 4 → 周四
    "Friday",     // 5 → 周五
    "Saturday"    // 6 → 周六
};

const CursorPosition cursorPositions[6] = {
    {24 + 0 * 8, 17, 24 + 4 * 8, 17},   // Year
    {24 + 5 * 8, 17, 24 + 7 * 8, 17},   // Month
    {24 + 8 * 8, 17, 24 + 10 * 8, 17},  // Day
    {16 + 0 * 12, 45, 16 + 2 * 12, 45}, // Hour
    {16 + 3 * 12, 45, 16 + 5 * 12, 45}, // Minute
    {16 + 6 * 12, 45, 16 + 8 * 12, 45}, // Second
};

// 全局变量定义
ScreenPage pageIndex = PAGE_TIME;

/**
 * @brief 功能函数：切换到下一个页面
 *
 * 循环切换页面：首页 -> range设置页 -> 历史页 ->
 * 由InputTask在用户按下KEY1时调用
 */
void ScreenPage_NextPage() {
    pageIndex++;
    if (pageIndex == PAGE_END) {
        pageIndex = PAGE_TIME;
    }
}

RangeEditIndex rangeEditIndex = RANGE_EDIT_TEMPERATURE_MIN;    // 当前选中的阈值编辑索引

/**
 * @brief 功能函数：切换到下一个阈值编辑项
 *
 * 循环切换：从当前项到下一项，达到末尾时切回第一项
 * 在阈值编辑编辑浏览模式下，由InputTask根据旋钮旋转调用
 */
void RangeEditIndex_Next() {
    rangeEditIndex++;
    if (rangeEditIndex == RANGE_EDIT_END) {
        rangeEditIndex = RANGE_EDIT_TEMPERATURE_MIN;
    }
}

/**
 * @brief 功能函数：切换到上一个阈值编辑项
 *
 * 循环切换：从当前项到上一项，达到第一项时切回末尾
 * 在阈值编辑编辑浏览模式下，由InputTask根据旋钮旋转调用
 */
void RangeEditIndex_Prev() {
    if (rangeEditIndex == RANGE_EDIT_TEMPERATURE_MIN) {
        rangeEditIndex = RANGE_EDIT_END - 1;
    } else {
        rangeEditIndex--;
    }
}

RangeEditState rangeEditState = RANGE_EDIT_STATE_NORMAL;   // 当前阈值编辑状态

/**
 * @brief 进入阈值编辑状态
 *
 * 切换到编辑模式，此时旋钮可以修改当前选中阈值项的值
 */
void RangeEditState_EnterEditing() {
    rangeEditState = RANGE_EDIT_STATE_EDITING;
}

/**
 * @brief 退出阈值编辑状态
 *
 * 切换回浏览模式，此时旋钮用于切换选中的阈值项
 */
void RangeEditState_QuitEditing() {
    rangeEditState = RANGE_EDIT_STATE_NORMAL;
}

/**
 * @brief 切换阈值编辑状态
 *
 * 在编辑模式和浏览模式之间切换
 * 由InputTask在用户按下KEY3时调用
 */
void RangeEditState_Toggle() {
    rangeEditState = (rangeEditState + 1) % 2;
}

/**
 * @brief 万年历的工具函数
 *
 * 旋钮选择
 * 获取每个月的天数和闰年的天数
 */
CalendarState calendarState = CalendarState_Normal;
SettingState settingState = Year;

void CalendarState_Toggle() {
    calendarState = (calendarState + 1) % 2;
}

void SettingState_Next() {
    if (settingState == End) {
        settingState = Year;
    } else {
        settingState++;
    }
}

void SettingState_Prev() {
    if (settingState == Year) {
        settingState = End - 1;
    } else {
        settingState--;
    }
}

uint8_t isLeapYear(int year) {
    if ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0))
        return 1;
    return 0;
}

uint8_t getDay(int mon, int year) {
    switch (mon){
        case 0:
            return 31;
            break;
        case 1:
            return isLeapYear(year) ? 29 : 28;
            break;
        case 2:
            return 31;
            break;
        case 3:
            return 30;
            break;
        case 4:
            return 31;
            break;
        case 5:
            return 30;
            break;
        case 6:
            return 31;
            break;
        case 7:
            return 31;
            break;
        case 8:
            return 30;
            break;
        case 9:
            return 31;
            break;
        case 10:
            return 30;
            break;
        case 11:
            return 31;
            break;
        default:
            return 30;
            break;
    }
}