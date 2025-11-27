#include "sys.h"         
#include "delay.h"       
#include "led.h"       
#include "ADS1292.h"
#include "Timer.h"
#include "dma.h"
#include "lcd_init.h"
#include "lcd.h"
#include "UI.h"
#include "math.h"
#include "key.h"
#include "arm_math.h"
#include "fdacoefs.h"
#include "ECG_ANA.h"

// --- 传感器头文件 ---
#include "lmt70.h"      
#include "adc.h"        
#include "mpu6050.h"    
#include "iic.h"        
#include "stepAlgorithm.h" 

// --- WIFI相关 ---
#include "esp8266wifi.h"
#include "usart.h" 

#include <stdio.h>      

// ... [原有全局变量] ...
s32 p_Temp[2]; 
s32 get_volt(u32 num);
__IO uint16_t ADCConvertedValue;
osc_window ecg_win;
extern __IO uint32_t sys_tick; 
uint32_t led_tick = 0; 
uint32_t ecg_tick = 0; 
int32_t ecg_sum_temp = 0; 
uint32_t ecg_sum_count = 0; 
int32_t ecg_avr = 0; 
int32_t ecg_fir_res; 
uint32_t ecg_x_value = 0; 
uint8_t ecg_x_ratio = 5; 
uint8_t heart_rate = 0; 
uint8_t filter_enable = 1; 

uint32_t mpu_tick = 0;      
accValue_t accValue;        
sportsInfo_t userSportsInfo; 
timeStamp_t stepTime;       
short aacx,aacy,aacz;       

uint32_t temp_tick = 0;     
double current_temp = 0;    
u8 display_buf[20];         

// WIFI发送控制
uint32_t wifi_tick = 0;

// --- 辅助函数 ---
double Calculate_LMT70_Temp(u16 adc_val) {
    double Voltage = (double)adc_val * (3.3 / 4096.0) * 1000.0; 
    double temp = -1.809628e-9 * pow(Voltage, 3) - 3.325395e-6 * pow(Voltage, 2) - 0.1814103 * Voltage + 205.5894;
    return temp;
}

void Update_Step_Time(uint32_t tick_ms) {
    uint32_t total_sec = tick_ms / 1000;
    stepTime.hour = (total_sec / 3600) % 24;
    stepTime.minute = (total_sec % 3600) / 60;
    stepTime.second = total_sec % 60;
    stepTime.twentyMsCount = (tick_ms % 1000) / 20;
}

s32 get_volt(u32 num) {       
    s32 temp;
    temp = num;
    temp <<= 8;
    temp >>= 8;
    return temp;
}

// WIFI发送字节函数
void ESP_Send_Byte(u8 data) {
    // [修改] 改为使用 USART1 发送
    USART_SendData(USART1, data);
    while(USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
}

// WIFI发送数据包函数
void WIFI_Send_Packet(u8 type, u8* pData, u8 len) {
    u8 i;
    ESP_Send_Byte(0x5A); // 帧头
    ESP_Send_Byte(type); // 类型
    for(i=0; i<len; i++) {
        ESP_Send_Byte(pData[i]); // 数据
    }
}

// --- 主函数 ---
int main(void)
{   
    // --- 变量声明区 (必须在所有执行语句之前) ---
    u32 cannle[2]; 
    u16 adcx;           
    u8 mpu_id;
    
    // 用于 WIFI 发送的临时变量
    u8 data_buf[10];
    u16 temp_int;
    u32 steps;
    u16 dist_val;
    
    // 用于心电发送的临时变量
    int32_t val;
    u8 wave_byte;

    // --- 系统初始化 ---
    SystemInit();   
    delay_init();
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    LED_Init();
    BEE_Init();
    LCD_Init();
    LCD_Fill(0,0,LCD_W,LCD_H,BLACK);
    LCD_Fill(0,219,LCD_W,LCD_H,BLUE); 
    
    LCD_ShowChinese(5, 222, "心率", WHITE, BLUE, 16, 0);
    LCD_ShowChinese(85, 222, "温度", WHITE, BLUE, 16, 0);
    LCD_ShowChinese(165, 222, "步数", WHITE, BLUE, 16, 0);
    LCD_ShowChinese(245, 222, "距离", WHITE, BLUE, 16, 0);

    osc_init(&ecg_win,0,0,320,220);     
    ecg_fir_tilter_init();              

    // 传感器初始化
    ADS1292_Init(); 
    Adc_Init();     
    IIC_init();     
    
    // MPU6050 初始化
    mpu_id = MPU_Read_Byte(0x75); 
    if(mpu_id == 0x68 || mpu_id == 0x69 || mpu_id == 0x70) {
        MPU_Init(); 
    }

	// [修改] 初始化串口1用于WIFI通信，波特率 115200
    uart1_init(115200);
	
    // ESP8266 WIFI 初始化
    LCD_ShowString(0, 0, "WIFI Init...", WHITE, BLACK, 16, 0);
    
    if(esp8266_init() == 1) {
        LCD_ShowString(0, 0, "WIFI OK     ", GREEN, BLACK, 16, 0);

    } else {
        LCD_ShowString(0, 0, "WIFI ERR    ", RED, BLACK, 16, 0);
    }
    delay_ms(1000);
    LCD_Fill(0,0,LCD_W,20,BLACK); // 清屏

    // ADS1292 启动
    while(Set_ADS1292_Collect(0)) { 
        DS3 = !DS3; 
        delay_ms(100);
    }
    
    TIM2_Init(10,7200); 
    EXTI->IMR |= EXTI_Line8; 

    while(1)
    {           
        // LED 闪烁
        if(sys_tick - led_tick >= 1000) {
            led_tick = sys_tick;
            DS3 = !DS3;
        }

        // MPU6050 任务
        if(sys_tick - mpu_tick >= 20) {
            mpu_tick = sys_tick;
            MPU_Get_Accelerometer(&aacx, &aacy, &aacz);
            accValue.accX = ((float)aacx / 16384.0f) * 10.0f;
            accValue.accY = ((float)aacy / 16384.0f) * 10.0f;
            accValue.accZ = ((float)aacz / 16384.0f) * 10.0f;
            Update_Step_Time(sys_tick);
            userSportsInfo = *onSensorChanged(&accValue, &stepTime);
            LCD_ShowIntNum(205, 222, userSportsInfo.stepCount, 4, WHITE, BLUE, 16);
            LCD_ShowIntNum(285, 222, (u16)userSportsInfo.distance, 3, WHITE, BLUE, 16);
        }

        // LMT70 任务
        if(sys_tick - temp_tick >= 500) {
            temp_tick = sys_tick;
            adcx = Get_Adc_Average(ADC_Channel_1, 10); 
            current_temp = Calculate_LMT70_Temp(adcx);
            if(current_temp < 0) current_temp = 0; 
            sprintf((char*)display_buf, "%.1f", current_temp);
            LCD_ShowString(125, 222, display_buf, WHITE, BLUE, 16, 0);
        }
        
        // WIFI 数据发送任务 (每 500ms 发送一次状态)
        if(sys_tick - wifi_tick >= 500) {
            wifi_tick = sys_tick;
            
            // 1. 发送心率 (0x01)
            data_buf[0] = heart_rate;
            WIFI_Send_Packet(0x01, data_buf, 1);
            
            // 2. 发送温度 (0x02)
            temp_int = (u16)(current_temp * 100); // 放大100倍传
            data_buf[0] = temp_int / 100; // 整数部分
            data_buf[1] = temp_int % 100; // 小数部分
            WIFI_Send_Packet(0x02, data_buf, 2);
            
            // 3. 发送步数 (0x03) - 4字节
            steps = userSportsInfo.stepCount;
            data_buf[0] = (steps >> 24) & 0xFF;
            data_buf[1] = (steps >> 16) & 0xFF;
            data_buf[2] = (steps >> 8) & 0xFF;
            data_buf[3] = steps & 0xFF;
            WIFI_Send_Packet(0x03, data_buf, 4);

            // 4. 发送距离 (0x04) - 2字节 (整数.小数)
            dist_val = (u16)(userSportsInfo.distance * 100);
            data_buf[0] = dist_val / 100; 
            data_buf[1] = dist_val % 100;
            WIFI_Send_Packet(0x04, data_buf, 2);
        }

        // 心电数据处理
        if(ads1292_recive_flag)     
        {
            cannle[0] = ads1292_Cache[3]<<16 | ads1292_Cache[4]<<8 | ads1292_Cache[5];     
            cannle[1] = ads1292_Cache[6]<<16 | ads1292_Cache[7]<<8 | ads1292_Cache[8];
            p_Temp[0] = get_volt(cannle[0]); 
            p_Temp[1] = get_volt(cannle[1]); 
            ecg_sum_temp += p_Temp[1];          
            ecg_sum_count++;                    
            
            if(ecg_sum_count >= ecg_x_ratio)    
            {
                ecg_avr = ecg_sum_temp / ecg_x_ratio;                 
                if(filter_enable) ecg_fir_res = (int32_t)ecg_fir_tilter(ecg_avr);     
                else ecg_fir_res = ecg_avr;
                
                osc_refresh(&ecg_win, ecg_x_value++, ecg_fir_res);    
                
                // [新增] 发送心电波形 (0x00)
                // 使用之前声明的 val 和 wave_byte 变量
                val = ecg_fir_res;
                // 简单限幅与缩放
                val = (val / 50) + 128; 
                if(val > 255) val = 255;
                if(val < 0) val = 0;
                wave_byte = (u8)val;
                
                // 发送波形数据
                WIFI_Send_Packet(0x00, &wave_byte, 1);

                ecg_sum_count = 0;  
                ecg_sum_temp = 0;   
                LCD_ShowIntNum(45, 222, heart_rate, 3, WHITE, BLUE, 16); 
            }
            ads1292_recive_flag = 0;
        }
    }
}
