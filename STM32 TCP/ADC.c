#include "adc.h"
#include "delay.h"

// --- 修改点：适配用户新引脚 (PA1, PA2) ---
#define LMT70_ADC_GPIO_PORT    GPIOA
#define LMT70_ADC_GPIO_PIN     GPIO_Pin_1    // TAO 改接 PA1
#define LMT70_ADC_CHANNEL      ADC_Channel_1 // PA1 对应 ADC 通道 1

#define LMT70_CTRL_GPIO_PORT   GPIOA
#define LMT70_CTRL_GPIO_PIN    GPIO_Pin_2    // TON 改接 PA2

// 初始化函数 (保持逻辑不变，只变了引脚)
void Adc_Init(void)
{ 	
    ADC_InitTypeDef ADC_InitStructure; 
    GPIO_InitTypeDef GPIO_InitStructure;

    // 1. 开启时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_ADC1, ENABLE );	  
    RCC_ADCCLKConfig(RCC_PCLK2_Div6);   // 12MHz

    // 2. 配置 ADC 模拟输入引脚 (PA1)
    GPIO_InitStructure.GPIO_Pin = LMT70_ADC_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN; 
    GPIO_Init(LMT70_ADC_GPIO_PORT, &GPIO_InitStructure);	

    // 3. 配置 LMT70 控制引脚 (PA2)
    GPIO_InitStructure.GPIO_Pin = LMT70_CTRL_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; 
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LMT70_CTRL_GPIO_PORT, &GPIO_InitStructure);
    
    // 默认开启
    GPIO_SetBits(LMT70_CTRL_GPIO_PORT, LMT70_CTRL_GPIO_PIN);

    // 4. ADC 配置 (不变)
    ADC_DeInit(ADC1);  
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
    ADC_InitStructure.ADC_NbrOfChannel = 1;
    ADC_Init(ADC1, &ADC_InitStructure);	  
  
    ADC_Cmd(ADC1, ENABLE);
    ADC_ResetCalibration(ADC1);	 
    while(ADC_GetResetCalibrationStatus(ADC1));	
    ADC_StartCalibration(ADC1);	 
    while(ADC_GetCalibrationStatus(ADC1));	 
}				  

u16 Get_Adc(u8 ch)   
{
    ADC_RegularChannelConfig(ADC1, ch, 1, ADC_SampleTime_239Cycles5 );	  			    
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);		
    while(!ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC ));
    return ADC_GetConversionValue(ADC1);
}

u16 Get_Adc_Average(u8 ch, u8 times)
{
    u32 temp_val = 0;
    u8 t;
    for(t = 0; t < times; t++)
    {
        temp_val += Get_Adc(ch);
        delay_ms(5);
    }
    return temp_val / times;
}
