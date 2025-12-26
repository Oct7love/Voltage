#ifndef __OLED_APP_H
#define __OLED_APP_H

#include "stdint.h"
#include "oled.h"

int Oled_Printf(uint8_t x, uint8_t y, const char *format, ...);
void oled_task(void);



#endif 
