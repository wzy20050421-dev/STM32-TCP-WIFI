#ifndef __LMT70_H
#define __LMT70_H

#include "sys.h"  // 包含 GPIO 相关头文件（假设 sys.h 已定义 GPIO_TypeDef 等）

// PA1 作为 T_ON 使能引脚的宏定义（高电平使能）
#define T_ON_HIGH    GPIOA->BSRR = GPIO_Pin_1
#define T_ON_LOW     GPIOA->BRR  = GPIO_Pin_1  // 可选，低电平禁用

void LMT70_Init(void);

#endif
