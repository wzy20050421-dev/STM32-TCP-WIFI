#ifndef __TCP_SERVER_H_
#define __TCP_SERVER_H_

#include "stm32f10x.h"
void client_tx_u8_data(uint8_t data_id,uint8_t data);
//void client_tx_int32_data(uint8_t data_id,int32_t data);
void client_tx_float_data(uint8_t data_id,float data);


#endif

