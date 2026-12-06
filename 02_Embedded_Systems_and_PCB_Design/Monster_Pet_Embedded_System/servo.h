#ifndef SERVO_H
#define SERVO_H

#include <stdint.h>

void Servo_Init(void);
void Servo_MoveToAngle(uint16_t *current_us, uint8_t target_angle);

#endif
