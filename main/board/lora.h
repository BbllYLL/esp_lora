#ifndef __LORA_H__
#define __LORA_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "myconfig.h"

/* 通过改变M0 M1的引脚即可配置lora */
 enum lora_mode
{
	transferMode=0,
	worMode=1,
	configMode=2,
	sleepMode=3
};

/* lora模块寄存器结构体 */
typedef union{
	struct{
		uint8_t ADDH ;
		uint8_t ADDL ;
		uint8_t NETID ;
		uint8_t REG0 ;
		uint8_t REG1 ;
		uint8_t REG2 ;
		uint8_t REG3 ;
		uint8_t CRYPT_H ;
		uint8_t CRYPT_L ;
	}value;
	uint8_t word[9];
}lora_reg;

void lora_uart_init(int baud);
void lora_gpio_init(void);
void lora_host_config(void);
uint32_t lora_send_data(uint8_t* data,uint32_t len);
void lora_init(void);










#endif