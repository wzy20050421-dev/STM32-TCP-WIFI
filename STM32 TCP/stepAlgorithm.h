#ifndef _STEP_ALGORITHM_H
#define _STEP_ALGORITHM_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mpu6050.h"

// 手动定义时间戳结构体 (因为你没有 rtc.h)
typedef struct 
{
    u8 hour;
    u8 minute;
    u8 second;
    u8 twentyMsCount; // 20ms 计数
} timeStamp_t;

// 简化的运动信息结构体 (只保留距离和步数)
typedef struct 
{
    float distance; // 走路路程，单位为m
    u32 stepCount;  // 步数
} sportsInfo_t;

// 函数声明 (去掉了 personInfo 参数)
sportsInfo_t *onSensorChanged(accValue_t *pAccValue, timeStamp_t *timeStamp_p);
sportsInfo_t *DetectorNewStep(float values, timeStamp_t *timeStamp_p); 
u8 DetectorPeak(float newValue, float oldValue);
float Peak_Valley_Thread(float value);
float averageValue(float value[], int n);

#ifdef __cplusplus
}
#endif

#endif
