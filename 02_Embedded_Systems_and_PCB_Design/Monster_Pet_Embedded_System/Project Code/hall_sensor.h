// hall_sensor.h
#ifndef HALL_SENSOR_H
#define HALL_SENSOR_H

#include <stdint.h>
#include <stdbool.h>

void HallSensor_Init(void);
bool HallSensor_IsDetected(void);   // 1 = magnet present, 0 = not

#endif
