#include "esp8266wifi.h"
#include "delay.h"
#include <stdio.h>
#include <stdarg.h>
#include "usart.h"
#include "lcd.h"
#include "string.h" // 必须包含，用于strncpy

/*****esp8266初始化部分*****/

// ============================================================
// 【检查】建议先用手机开一个 2.4G 的热点进行测试，排除路由器问题
// ============================================================
const uint8_t wifi_name[20]	= "she"; 
const uint8_t wifi_pass[20]	= "wzywzywzy";
const uint8_t wifi_ip[32]   = "192.168.219.47"; 
const uint8_t wifi_port[6]  = "8090";        

uint8_t server_sta = 0; 
uint8_t wifi_sta = 0;   

__IO uint8_t TCP_RX_TEMP;
// 增加一个调试缓冲区，用于在LCD显示错误原因
char debug_buf[32]; 
int debug_idx = 0;

void USART1_IRQHandler(void)		
{
	if(USART1->SR & (uint32_t)USART_SR_RXNE)
	{
		TCP_RX_TEMP = USART1->DR;
		add_mes_buf(TCP_RX_TEMP);
        
        // 同时也存一份到调试缓冲区，供LCD显示
        if(debug_idx < 30) {
            debug_buf[debug_idx++] = TCP_RX_TEMP;
            debug_buf[debug_idx] = '\0';
        }
	}
}

// 辅助函数：强制清空
void force_clear_buf(void) {
    // 利用 find_str_del 的清除机制 (参数1为1时强制清除)
    // 这是一个 trick，确保 num 被 serial_config.c 复位
    find_str_del("~!@#", 1); 
    debug_idx = 0;
    memset(debug_buf, 0, 32);
}

uint8_t esp8266_init(void)
{
	uint8_t conn_server_n = 0;		
	uint8_t conn_wifi_n = 0;
    int i; 
	
	set_config_mode();				

    LCD_ShowString(0, 20, "1.Check HW...", WHITE, BLACK, 16, 0);
	
	while(1)
	{
		if(test_at()) 
		{
			break;	
		}
		else
		{
			close_tran();	
			LCD_ShowString(0, 20, "1.HW: Offline!", RED, BLACK, 16, 0);
            delay_ms(500);
		}
	}

    LCD_ShowString(0, 20, "1.HW OK      ", GREEN, BLACK, 16, 0);
	close_huixian();
	set_client();

	// --- 阶段2：连接 WIFI ---
    LCD_ShowString(0, 40, "2.Wifi Conn...", WHITE, BLACK, 16, 0);
    
	while(is_connect_ap() == 0) 
	{
		conn_wifi_n++;
		if(conn_wifi_n > 2) // 尝试2次
		{
			wifi_sta = WIFI_OFF_LINE;	
            LCD_ShowString(0, 40, "2.Wifi Fail!  ", RED, BLACK, 16, 0);
            
            // 【关键】显示 ESP8266 到底回复了什么
            // 在屏幕下方显示回复内容
            LCD_ShowString(0, 100, "Err Msg:", YELLOW, BLACK, 16, 0);
            LCD_ShowString(0, 120, (u8*)debug_buf, WHITE, RED, 16, 0); 
            
			return 0; 
		}
		
		if(connect_ap()) 
		{
			auto_connect_ap();			
			break;
		}
	}
	
	wifi_sta = WIFI_ON_LINE;	
    LCD_ShowString(0, 40, "2.Wifi OK     ", GREEN, BLACK, 16, 0);

	// --- 阶段3：连接服务器 ---
    LCD_ShowString(0, 60, "3.Server Conn.", WHITE, BLACK, 16, 0);

	#if UDP_MODE
	while(is_connect_ap()!=2)
	#else
	while(is_connect_ap()!=3) 
	#endif
	{
		conn_server_n++;
		if(conn_server_n > SERVER_CONN_TIMES) 
		{
			server_sta = SERVER_OFF_LINE;	
            LCD_ShowString(0, 60, "3.Server Fail!", RED, BLACK, 16, 0);
			return 0 ; 
		}
		
		if(connect_server())	
		{
			break; 
		}
        LCD_ShowString(0, 60, "3.Retry Svr...", YELLOW, BLACK, 16, 0);
	}
	
    LCD_ShowString(0, 60, "3.Server OK   ", GREEN, BLACK, 16, 0);
	server_sta = SERVER_ON_LINE;

    // --- 阶段4：开启透传 ---
    LCD_ShowString(0, 80, "4.Start Tran..", WHITE, BLACK, 16, 0);
	set_mode1();
	if(start_tran())
	{
		set_tran_mode();
        LCD_ShowString(0, 80, "4.Tran OK     ", GREEN, BLACK, 16, 0);
	}
	else
	{
        LCD_ShowString(0, 80, "4.Tran Fail!  ", RED, BLACK, 16, 0);
		return 0; 
	}
	
	return 1; 
}

uint8_t test_at()
{
	return 	send_cmd_wait((uint8_t*)"AT\r\n",4,100);
}

uint8_t close_huixian()
{
	return send_cmd_wait((uint8_t*)"ATE0\r\n",6,50);
}

uint8_t set_client()
{
	return send_cmd_wait((uint8_t*)"AT+CWMODE=1\r\n",13,50);
}

uint8_t is_connect_ap()
{
	USARTx_Send(USART1,(uint8_t*)"AT+CIPSTATUS\r\n",14);
	delay_ms(50);
	
	if(find_str_del(AP2,0))	return 2;
	if(find_str_del(AP3,0))	return 3;
	if(find_str_del(AP4,0))	return 4;
	
    force_clear_buf();
	return 0;
}

uint8_t auto_connect_ap()
{
	return send_cmd_wait((uint8_t*)"AT+CWAUTOCONN=1\r\n",17,50);
}

// [修改] 智能连接函数
uint8_t connect_ap()
{
    int i;
    
    // 1. 强制清空
    force_clear_buf();
    
    // 2. 发送指令
	tcp_data_printf("AT+CWJAP=\"%s\",\"%s\"\r\n",wifi_name,wifi_pass);
	
    // 3. 轮询查找 OK
    // ESP8266 连接 WiFi 最长可能需要 7-10秒
    for(i=0; i<100; i++)
    {
        delay_ms(100);
        if(find_str_del(OK, 0)) // 找到了
        {
            force_clear_buf();
            return 1;
        }
        
        // 如果出现 FAIL，提前结束
        if(strstr(debug_buf, "FAIL")) return 0;
    }
	
	return 0;
}

#if UDP_MODE
uint8_t connect_server() { return 0; }
#else
uint8_t connect_server()
{
    force_clear_buf();
	tcp_data_printf("AT+CIPSTART=\"TCP\",\"%s\",%s\r\n",wifi_ip,wifi_port);
	delay_ms(2000);	
	if(find_str_del("CONNECT",1)) return 1;
	return 0;
}
#endif

uint8_t disconnect_server()
{
	return send_cmd_wait((uint8_t*)"AT+CIPCLOSE\r\n",13,100);
}

uint8_t set_mode1()
{
	return send_cmd_wait((uint8_t*)"AT+CIPMODE=1\r\n",14,50);
}

uint8_t start_tran()
{
	USARTx_Send(USART1,(uint8_t*)"AT+CIPSEND\r\n",12);
	delay_ms(50);
	if(find_str_del(">",1)) return 1;
	return 0;
}

uint8_t close_tran()
{
	USARTx_Send(USART1,(uint8_t*)"+++",3);
	delay_ms(500);
	USARTx_Send(USART1,(uint8_t*)"\r\n",2);
	delay_ms(100);
	if(test_at()) return 1;
	return 0;
}

void set_tran_mode()
{
	wifi_work_mode=_WIFI_TRAN_MODE;
}

void set_config_mode()
{
	wifi_work_mode=_WIFI_CONFIG_MODE;
    force_clear_buf();
}

uint8_t get_work_mode()
{
	return wifi_work_mode;
}

uint8_t send_cmd_wait(uint8_t *str,uint8_t len,u32 d_ms)
{
	USARTx_Send(USART1,str, len);
	delay_ms(d_ms);
	if(find_str_del(OK,1)) return 1;
	return 0;
}
