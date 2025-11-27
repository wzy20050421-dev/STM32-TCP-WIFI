#include "stepAlgorithm.h"
#include "math.h"
#include "mpu6050.h"

#define TRUE 1     
#define FALSE 0
#define VALUE_NUM 4
// 默认身高 175cm，用于估算步长计算距离
#define DEFAULT_HEIGHT 175.0f 

// --- 局部变量 ---
float oriValues[3] = {0};    
float tempValue[VALUE_NUM] ={0};  
int tempCount = 0;  
u8 isDirectionUp = FALSE;  
int continueUpCount = 0;  
int continueUpFormerCount = 0;  
u8 lastStatus = FALSE;  
float peakOfWave = 0;  
float valleyOfWave = 0;  
long timeOfThisPeak = 0;  
long timeOfLastPeak = 0;  
long timeOfNow = 0;  
float gravityNew = 0;  
float gravityOld = 0;  
float initialValue = (float) 1.3;  
float ThreadValue = (float) 2.0;

// 行走信息: 里程、步数
static sportsInfo_t sportsInfo;
// static u8 stepTempCount = 0; // [修改点] 移除了缓存计步变量

/* 核心处理函数 */
sportsInfo_t *onSensorChanged(accValue_t *pAccValue, timeStamp_t *timeStamp_p) {  
    accValue_t *p = pAccValue;
    timeStamp_t *time_p = timeStamp_p;
    
    oriValues[0] = p->accX;
    oriValues[1] = p->accY;
    oriValues[2] = p->accZ;
    
    // 三轴合成向量 (求模)
    gravityNew = (float) sqrt(oriValues[0] * oriValues[0]  
                            + oriValues[1] * oriValues[1] + oriValues[2] * oriValues[2]);  

    // 检测步子
    return DetectorNewStep(gravityNew, time_p); 
}  

/* 步数检测核心逻辑 */
sportsInfo_t *DetectorNewStep(float values, timeStamp_t *timeStamp_p) 
{  
    static u32 time_old;
    static u32 step_per_2_second;  // 每两秒所走的步数
    float step_lenth, walk_distance;
    u32 time_now;
    timeStamp_t *time_p = timeStamp_p;
    
    if (gravityOld == 0) {  
        gravityOld = values;  
    } else {  
        if (DetectorPeak(values, gravityOld)) // 检测到波峰
        {  
            timeOfLastPeak = timeOfThisPeak; 
            // 将时间戳转换为毫秒
            time_now = timeOfNow = ((time_p->hour*60 + time_p->minute)*60 + time_p->second)*1000 + time_p->twentyMsCount*20; 
            
            // 判定为有效一步的条件：时间差 > 250ms 且 波峰波谷差 > 阈值
            if ((timeOfNow - timeOfLastPeak >= 250) && (peakOfWave - valleyOfWave >= ThreadValue))
            {  
                timeOfThisPeak = timeOfNow; 
                
                // [修改点] === 直接计步，取消5步防抖缓存 ===
                sportsInfo.stepCount++; 
                // =====================================
                
                step_per_2_second++;
                
                // --- 距离计算逻辑 (每2秒结算一次) ---
                if((time_now - time_old) >= 2000)    
                {
                    // 根据频率动态调整步长系数 (基于 DEFAULT_HEIGHT)
                    if(step_per_2_second == 1)      step_lenth = DEFAULT_HEIGHT/5;
                    else if(step_per_2_second == 2) step_lenth = DEFAULT_HEIGHT/4;
                    else if(step_per_2_second == 3) step_lenth = DEFAULT_HEIGHT/3;
                    else if(step_per_2_second == 4) step_lenth = DEFAULT_HEIGHT/2;
                    else if(step_per_2_second == 5) step_lenth = DEFAULT_HEIGHT/1.2f;
                    else if(step_per_2_second == 7) step_lenth = DEFAULT_HEIGHT;
                    else if(step_per_2_second >= 8) step_lenth = DEFAULT_HEIGHT*1.2f;
                    else step_lenth = 0;
                    
                    walk_distance = step_per_2_second * step_lenth / 100.0f; // 除以100把cm转为m
                    sportsInfo.distance += walk_distance; // 累加距离       
                    step_per_2_second = 0;
                    time_old = time_now;
                }   
                
                // [修改点] === 已删除原有的连续5步判断逻辑 ===
            }  
            
            // 动态更新阈值
            if (timeOfNow - timeOfLastPeak >= 250 && (peakOfWave - valleyOfWave >= initialValue)) {  
                timeOfThisPeak = timeOfNow;  
                ThreadValue = Peak_Valley_Thread(peakOfWave - valleyOfWave); 
            }  
        }  
    }  
    gravityOld = values;  
    return &sportsInfo;
}

/* 波峰检测 (保持不变) */
u8 DetectorPeak(float newValue, float oldValue) 
{  
    lastStatus = isDirectionUp;  
    if (newValue >= oldValue) {  
        isDirectionUp = TRUE;  
        continueUpCount++;  
    } else {  
        continueUpFormerCount = continueUpCount;  
        continueUpCount = 0;  
        isDirectionUp = FALSE;  
    }  
  
    // 注意：这里保留了之前修改过的阈值 11.0f (如果是20可能太难触发)
    if ((!isDirectionUp) && lastStatus && (continueUpFormerCount >= 2 && oldValue >= 11.0f)) {  
        peakOfWave = oldValue;  
        return TRUE;  
    } else if ((!lastStatus) && isDirectionUp) {  
        valleyOfWave = oldValue;  
        return FALSE;  
    } else {  
        return FALSE;  
    }  
}

/* 阈值均值计算 (保持不变) */
float Peak_Valley_Thread(float value) 
{  
    float tempThread = ThreadValue; 
    u8 i = 0;
    if (tempCount < VALUE_NUM) {  
        tempValue[tempCount] = value;  
        tempCount++;  
    } else {  
        tempThread = averageValue(tempValue, VALUE_NUM);
        for ( i = 1; i < VALUE_NUM; i++) {  
            tempValue[i - 1] = tempValue[i];  
        }  
        tempValue[VALUE_NUM - 1] = value;  
    }  
    return tempThread;  
}

float averageValue(float value[], int n)
{  
    float ave = 0;  
    u8 i = 0;
    for (i = 0; i < n; i++) {  
        ave += value[i]; 
    }  
    ave = ave / VALUE_NUM; 
    if (ave >= 8) ave = (float) 4.3;  
    else if (ave >= 7 && ave < 8) ave = (float) 3.3;  
    else if (ave >= 4 && ave < 7) ave = (float) 2.3;  
    else if (ave >= 3 && ave < 4) ave = (float) 2.0;  
    else ave = (float) 1.3;  
    return ave;  
}
