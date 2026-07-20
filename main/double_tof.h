#ifndef DOUBLE_TOF_H
#define DOUBLE_TOF_H

#include <Adafruit_VL53L0X.h>
#include "dati_condivisi.h"

void tof_setup();
int16_t tof_measure_1();
int16_t tof_measure_2();
void setID();
void changeScanningMode();

#endif