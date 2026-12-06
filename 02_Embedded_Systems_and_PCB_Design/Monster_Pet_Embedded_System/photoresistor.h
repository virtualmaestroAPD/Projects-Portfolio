// photoresistor.h
#ifndef PHOTORESISTOR_H
#define PHOTORESISTOR_H

#include <stdint.h>
#include <stdbool.h>   

// Light thresholds (tweak later by testing ADC values)
#define PR_DARK_ENTER   1700   // below this -> go to sleep
#define PR_DARK_LEAVE   2600   // above this -> wake up

void     PhotoResistor_Init(void);
uint16_t PhotoResistor_ReadRaw(void);

// Returns true if the room is considered "dark"
bool PhotoResistor_IsDark(void);  

#endif
