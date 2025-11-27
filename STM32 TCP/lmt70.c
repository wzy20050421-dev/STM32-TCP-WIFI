#include "lmt70.h"

void LMT70_Init(void)
{
    GPIO_InitTypeDef  GPIO_InitStructure;
    
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);  // 使能 GPIOA 时钟
    
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;  // PA1
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;  // 推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;  // 修改：GPIO_KHz_50MHz -> GPIO_Speed_50MHz (标准枚举值)
    GPIO_Init(GPIOA, &GPIO_InitStructure);  // 初始化 GPIOA Pin1
    
    T_ON_HIGH;  // 使用宏使能 LMT70（高电平）
    // 或者直接写：GPIOA->BSRR = GPIO_Pin_1;
}
