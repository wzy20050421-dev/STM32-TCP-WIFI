#include "bt_debugger_f1.h"
#include "string.h"
#include "dma.h"
#include "usart.h"

//向蓝牙调试器上位机发送数据，主要为数据打包发送
//上位机使用APP，应用市场搜“蓝牙调试器”，在华为应用市场搜出的第一个结果就是。
//非常好用！！！

uint8_t bt_tx_buf[BT_FRAME_LEN] = {0};

//四个32位整数，输出至蓝牙上位机
void bt_tx_data(uint32_t data1 ,int32_t data2,int32_t data3,float data4,float data5)
{
	uint8_t i = 0;
	memset(bt_tx_buf,0,BT_FRAME_LEN);
	bt_tx_buf[0] = 0xA5;
	for( i = 0;i < 4; i ++ )
	{
		bt_tx_buf[i+1] = *((uint8_t *)(&data1) + i);
	}
	for( i = 0;i < 4; i ++ )
	{
		bt_tx_buf[i+5] = *((uint8_t *)(&data2) + i);
	}
	for( i = 0;i < 4; i ++ )
	{
		bt_tx_buf[i+9] = *((uint8_t *)(&data3) + i);
	}
	
	for(i = 1;i<BT_FRAME_LEN-2;i++)
	{
		bt_tx_buf[BT_FRAME_LEN-2] += bt_tx_buf[i];
	}
	
	bt_tx_buf[BT_FRAME_LEN-1] = 0x5A;
	USARTx_Send(USART3,bt_tx_buf,BT_FRAME_LEN);	//改成任意串口即可
}

