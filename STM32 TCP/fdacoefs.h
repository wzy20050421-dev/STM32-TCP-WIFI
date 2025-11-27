#ifndef fdacoefs_h
#define fdacoefs_h

#include "stm32f10x.h"
#include "arm_math.h"

#define TEST_LENGTH_SAMPLES 320         //采样点数
#define BLOCK_SIZE 1                   //调用一次arm_fir_f32处理采样点个数
#define NUM_TAPS 201                     //滤波器系数个数



void ecg_fir_tilter_init(void);
float ecg_fir_tilter(float input);

#endif

