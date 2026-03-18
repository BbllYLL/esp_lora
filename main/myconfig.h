#ifndef __MYCONFIG_H__
#define __MYCONFIG_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#include "driver/uart.h"
#include "string.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include <nvs_flash.h>
#include <esp_event.h>
#include <esp_wifi.h>
#include <esp_log.h>
#include <esp_netif.h>
#include <esp_netif_ip_addr.h>
#include "lwip/sockets.h"
#include "lwip/dns.h"
#include "lwip/netdb.h"
#include "esp_log.h"
#include "mqtt_client.h"
#include "cJSON.h"
#include <stdint.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "sys/queue.h"
#include "esp_err.h"
#include "esp_wifi_types.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "esp_smartconfig.h"


#include "board/wifi.h"
#include "app_wifi.h"
#include "board/lora.h"
#include "app_lora.h"

//

/*
    网关(主机)有哪些功能？
        1 上电时，发送查询命令，主要是维护从机信息结构体。
        2 间隔一定时间发送查询所有传感器数据。
        3 回应上位机的查询信息结构体json并查询从机。
        4 接收上位机设置json，并设置相应从机。


*/

/*
暂定
app_lora有三个任务 a接收从机数据解析处理        b往从机发送的命令     c间隔一定时间告诉任务b要查询所有传感器数据(自动查询)

app_wifi有两个任务 d接收上位机的数据解析处理    e往上位机发送数据

流程：
    0 上电后主机发送所有查询命令(如继电器状态，灯颜色，阈值) 主要是用来维护信息结构体。

    1 c间隔一定时间告诉b发送查询所有传感器数据任务，从机回应后由a处理并更新到信息结构体，主机会维护所有从机的信息结构体。(主线，实时监测的关键)
    2 上位机也会间隔一定时间查询主机的所有信息结构体的传感器数据，由d解析，d主要根据信息结构体解析，然后由e发回上位机。(次主线，发往上位机的关键)

    3 上位机发送查询命令，由d接收解析，由b发往从机，从机回应后由a解析后更新到信息结构体里，此时e再回应。总之d告诉b要发送查询特定命令了，b发送后

    4 上位机发送设置json，
    

*/


#define HOST_ADDL		0x01
#define HOST_ADDH		0x00
#define HOST_NETID		0x02
#define HOST_CH			0x0D
#define HOST_LORA_ID	0x0d020001
#define DATA_NUM		8
#define RELAY_NUM		2
#define LED_NUM			2
#define BUZZER_NUM		1

#include "slavelist.h"


#define crc16_l 0x16
#define crc16_h 0x16


#define arr_add_data(x,y) {\
            (*x) = y;\
             x++;\
        }



typedef enum
{
	LR_FRAME_HEAD_H = 0xff,
	LR_FRAME_HEAD_L = 0xfe,
	LR_FRAME_END_H  = 0xff,
	LR_FRAME_END_L  = 0xfd,
	
	LR_FRAME_QUERY  		= 0xaa,
	LR_FRAME_ASK_QUERY  = 0xba,
	
	LR_FRAME_SET    		= 0xad,
	LR_FRAME_ASK_SET		= 0xbd,
	
	LR_FRAME_QUERY_ALARM_VAL	  = 0xa1,
	LR_FRAME_QUERY_RELAY_STATE 	= 0xa2,
	LR_FRAME_QUERY_LED_COLOR 		= 0xa3,
	LR_FRAME_QUERY_BUZZER_STATE = 0xa4,
	LR_FRAME_QUERY_DATA_VAL			= 0xa5,
	
	LR_FRAME_SET_ALARM_VAL    = 0xd1,
	LR_FRAME_SET_RELAY_STATE  = 0xd2,
	LR_FRAME_SET_LED_COLOR    = 0xd3,
	LR_FRAME_SET_BUZZER_STATE = 0xd4,
	LR_FRAME_SET_DATA_ENABLE  = 0xd5,
}LR_FRAME;







extern QueueHandle_t lora_recv_queue;
extern QueueHandle_t lora_send_queue;
extern QueueHandle_t wifi_recv_queue;
extern QueueHandle_t wifi_send_queue;

#endif