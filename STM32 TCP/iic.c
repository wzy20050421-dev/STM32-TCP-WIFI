#include "iic.h"

void IIC_init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(IIC_GPIO_CLK, ENABLE);

    // SCL 推挽
    GPIO_InitStructure.GPIO_Pin = IIC_SCL_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; 
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(IIC_GPIO_PORT, &GPIO_InitStructure);

    // SDA 开漏
    GPIO_InitStructure.GPIO_Pin = IIC_SDA_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD; 
    GPIO_Init(IIC_GPIO_PORT, &GPIO_InitStructure);

    SHT_SCL_H;
    SHT_SDA_H;
}

void IIC_start(void)
{
    SHT_SDA_H;
    SHT_SCL_H;
    delay_us(4);
    SHT_SDA_L;
    delay_us(4);
    SHT_SCL_L;
}

void IIC_stop(void)
{
    SHT_SCL_L;
    SHT_SDA_L;
    delay_us(4);
    SHT_SCL_H;
    SHT_SDA_H;
    delay_us(4);
}

u8 IIC_wait_ack(void)
{
    u8 ucErrTime = 0;
    SHT_SDA_H; delay_us(1);
    SHT_SCL_H; delay_us(1);
    while(IIC_READ_SDA)
    {
        ucErrTime++;
        if(ucErrTime > 250) { IIC_stop(); return 1; }
    }
    SHT_SCL_L;
    return 0;
}

void IIC_ack(void)
{
    SHT_SCL_L;
    SHT_SDA_L;
    delay_us(2);
    SHT_SCL_H;
    delay_us(2);
    SHT_SCL_L;
}

void IIC_nack(void)
{
    SHT_SCL_L;
    SHT_SDA_H;
    delay_us(2);
    SHT_SCL_H;
    delay_us(2);
    SHT_SCL_L;
}

void IIC_sendbyte(u8 txd)
{
    u8 t;
    SHT_SCL_L;
    for(t = 0; t < 8; t++)
    {
        if((txd & 0x80) >> 7) SHT_SDA_H;
        else SHT_SDA_L;
        txd <<= 1;
        delay_us(2);
        SHT_SCL_H;
        delay_us(2);
        SHT_SCL_L;
        delay_us(2);
    }
    IIC_wait_ack(); // 自动等待ACK
}

u8 IIC_recvbyte(u8 ack)
{
    unsigned char i, receive = 0;
    SHT_SDA_H;
    for(i = 0; i < 8; i++)
    {
        SHT_SCL_L;
        delay_us(2);
        SHT_SCL_H;
        receive <<= 1;
        if(IIC_READ_SDA) receive++;
        delay_us(1);
    }
    if (!ack) IIC_nack();
    else IIC_ack();
    return receive;
}
