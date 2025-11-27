#ifndef __ECG_ANA_H__
#define __ECG_ANA_H__

#include "stm32f10x.h"
#include "UI.h"


void ecg_analyse(osc_window* win1,uint32_t time,uint8_t time_ratio);
extern  uint32_t R_tick ;			//控制检测R波的周期，防止误判
#endif
