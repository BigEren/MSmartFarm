//
// Created by agiao on 2026/6/13.
//

#ifndef MSMARTFARM_AHT20_H
#define MSMARTFARM_AHT20_H

#include "stm32f1xx_hal.h"
#include "i2c.h"
#include <stdint.h>

void AHT20_Init(void);
void AHT20_Read(float *temp, float *humi);

#endif //MSMARTFARM_AHT20_H
