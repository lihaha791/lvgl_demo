/*
* Copyright 2025 NXP
* NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
* accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
* activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
* comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
* terms, then you may not retain, install, activate or otherwise use the software.
*/

#ifndef WIDGET_INIT_H
#define WIDGET_INIT_H
#ifdef __cplusplus
extern "C" {
#endif


#include "../printer.h"

#if LV_USE_DEMO_Printer

void scrHome_clock_1_timer(lv_timer_t *timer);
/*
HANDLE OpenSerialPort(const char* portName, int baudRate);
void NiMingSendData_timer(lv_timer_t *timer);
*/

#endif

#ifdef __cplusplus
}
#endif
#endif
