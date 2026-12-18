//
// Created by agiao on 2026/6/13.
//

#ifndef MSMARTFARM_KET_H
#define MSMARTFARM_KET_H

#include "main.h"
#include "cmsis_os2.h"

#define delay(ms) osDelay(ms)

uint8_t isKey1_Pressed(void);
uint8_t isKey3_Pressed(void);


#endif //MSMARTFARM_KET_H
