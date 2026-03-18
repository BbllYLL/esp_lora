// @brief: 维护从机信息链表库
// @copyright: 
// @license: GPL
// @birth: created by Dablelv on 2024-01-17
// @version: V1.0
// @revision:

#ifndef __SLAVELIST_H__
#define __SLAVELIST_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include "myconfig.h"

/*
#define HOST_ADDL		0x01
#define HOST_ADDH		0x00
#define HOST_NETID		0x04
#define HOST_CH			0x0D
#define HOST_LORA_ID	0x0d040001
#define DATA_NUM		8
#define RELAY_NUM		2
#define LED_NUM			2
#define BUZZER_NUM		1
*/

typedef enum 
{
	SLAVE_ERR = -1,
	SLAVE_OK  =  0

}LIST_STATE;

typedef enum 
{
	SLAVE_STATE_NORMAL  = 0,
	SLAVE_STATE_DECON = 1,

}SLAVE_STATE;

/* 从机结构体 */
typedef struct SLAVE
{
	uint32_t	lora_id;
	uint8_t		data_en[DATA_NUM];				//对应6个传感器和2个温湿度的使能
	uint16_t	data_alarm_value[DATA_NUM];		//对应阈值
	uint16_t	data_value[DATA_NUM];			//监测的数据
	uint8_t		relay_state[RELAY_NUM];			//两个继电器的状态
	uint32_t	led_color[LED_NUM];				//两个灯的颜色
	uint8_t		buzzer_state[BUZZER_NUM];		//蜂鸣器的状态
	SLAVE_STATE slave_state;					//从机的状态

	uint32_t    mytimestamp;					//主机和从机之间自定义的时间戳
}slave_t;
/* 从机链表 */
typedef struct SLAVE_L
{
	slave_t data;				//数据域 建议用变量，因为只需要分配一次内存就行,方便管理
	struct SLAVE_L *next;		//指针域，指向下一节点
}slave_l;


/* 主机结构体 维护从机链表以及自身信息 */
typedef struct HOST
{
	slave_l * slave_list_head;
	uint32_t curmytimestamp; 		//当前主机和从机定义的时间戳
	uint32_t curtimestamp[32];		//当前主机和上位机定义的时间戳

}host_t;



extern host_t* host_msg;

void slavelist_printf_loraid(slave_l* head);
void slavelist_printf(slave_l* head);

LIST_STATE slavelist_delby_loraid(slave_l* head, uint32_t loraid);
slave_l* slavelist_findby_loraid(slave_l* head,uint32_t loraid);
LIST_STATE slavelist_add(slave_l* head, slave_t slave);
slave_l* slavelist_init(void);



#endif
