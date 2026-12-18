#include "key.h"

#define IS_KEY1_PRESSED() (HAL_GPIO_ReadPin(Key1_GPIO_Port, Key1_Pin) == GPIO_PIN_RESET)
#define IS_KEY3_PRESSED() (HAL_GPIO_ReadPin(Key3_GPIO_Port, Key3_Pin) == GPIO_PIN_RESET)

uint8_t isKey1_Pressed(void) {
    static uint8_t Pressed = 0;
    if (IS_KEY1_PRESSED() && !Pressed) {
        delay(10);
        if (IS_KEY1_PRESSED()) {
            Pressed = 1;
            return 1;
        }
    }
    if (Pressed && !IS_KEY1_PRESSED()) {
        Pressed = 0;
    }
    return 0;
}

uint8_t isKey3_Pressed(void) {
    static uint8_t Pressed = 0;
    if (IS_KEY3_PRESSED() && !Pressed) {
        delay(10);
        if (IS_KEY3_PRESSED()) {
            Pressed = 1;
            return 1;
        }
    }
    if (Pressed && !IS_KEY3_PRESSED()) {
        Pressed = 0;
    }
    return 0;
}