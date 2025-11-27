#ifndef __IIC_H
#define __IIC_H
#include "sys.h" 
#include "delay.h"

// --- 修改点：适配用户新引脚 (PB7, PB8) ---
// 设定 SCL 接 PB8 (保持不变)
// 设定 SDA 接 PB7 (原 PB9 改为 PB7)
#define IIC_SCL_PIN     GPIO_Pin_8
#define IIC_SDA_PIN     GPIO_Pin_7
#define IIC_GPIO_PORT   GPIOB
#define IIC_GPIO_CLK    RCC_APB2Periph_GPIOB

// 以下宏操作不需要动，它们会自动引用上面的 PIN 定义
#define SHT_SCL_H       GPIO_SetBits(IIC_GPIO_PORT, IIC_SCL_PIN)
#define SHT_SCL_L       GPIO_ResetBits(IIC_GPIO_PORT, IIC_SCL_PIN)
#define SHT_SDA_H       GPIO_SetBits(IIC_GPIO_PORT, IIC_SDA_PIN)
#define SHT_SDA_L       GPIO_ResetBits(IIC_GPIO_PORT, IIC_SDA_PIN)
#define IIC_READ_SDA    GPIO_ReadInputDataBit(IIC_GPIO_PORT, IIC_SDA_PIN)

// 函数声明
void IIC_init(void);
void IIC_start(void);
void IIC_stop(void);
void IIC_sendbyte(u8 txd);
u8 IIC_recvbyte(u8 ack);
u8 IIC_wait_ack(void);
void IIC_ack(void);
void IIC_nack(void);

#endif



