#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "myconfig.h"

host_t* host_msg;

slave_l* slave_list_head;

/* 假装制造从机链表 模拟运行 */
void fun1()
{
    

    host_msg->slave_list_head = slavelist_init();

    

    uint8_t i;
    uint8_t j;

    /* 模拟生成三个从机 */
    slave_t s[3];
    s[0].lora_id = 0x0d020002;
    s[1].lora_id = 0x0d020003;
    s[2].lora_id = 0x0d020004;
    for(i=0;i<8;i++)
    {

        host_msg->slave_list_head->data.data_value[i] = 0;
        host_msg->slave_list_head->data.data_alarm_value[i] = 0;
        host_msg->slave_list_head->data.data_en[i] = 0;

        s[0].data_value[i] = 0;
        s[0].data_alarm_value[i] =0;
        s[0].data_en[i] = 0;

        s[1].data_value[i] = 0;
        s[1].data_alarm_value[i] =0;
        s[1].data_en[i] = 0;

        s[2].data_value[i] = 0;
        s[2].data_alarm_value[i] = 0;
        s[2].data_en[i] = 0;
    }
    for(i=0;i<2;i++)
    {
        host_msg->slave_list_head->data.led_color[i] = 0;

        s[0].led_color[i] = 0x000000;
        s[1].led_color[i] = 0x000000;
        s[2].led_color[i] = 0x000000;

        host_msg->slave_list_head->data.relay_state[i] = 0;
        s[0].relay_state[i] = 0;
        s[1].relay_state[i] = 0;
        s[2].relay_state[i] = 0;

    }
    
    host_msg->slave_list_head->data.buzzer_state[0] = 0;
    s[0].buzzer_state[0] = 0;
    s[1].buzzer_state[0] = 0;
    s[2].buzzer_state[0] = 0;

    host_msg->slave_list_head->data.slave_state = SLAVE_STATE_NORMAL;
    s[0].slave_state = SLAVE_STATE_NORMAL;
    s[1].slave_state = SLAVE_STATE_NORMAL;
    s[2].slave_state = SLAVE_STATE_NORMAL;

    host_msg->slave_list_head->data.mytimestamp = 0x01;
    s[0].mytimestamp = 0x01;
    s[1].mytimestamp = 0x01;
    s[2].mytimestamp = 0x01;

    slavelist_add(host_msg->slave_list_head, s[0]);
    slavelist_add(host_msg->slave_list_head, s[1]);
    //slavelist_add(host_msg->slave_list_head, s[2]);

    host_msg->curmytimestamp = 0x00;

    slavelist_printf(host_msg->slave_list_head);
  
}

void fun2()
{
    uint8_t i;
    /* loraid 把2改成5 并修改一个参数 */
    slave_l* p1 = slavelist_findby_loraid(host_msg->slave_list_head, 0x0d020002);
    p1->data.lora_id = 0x0d020005;
    p1->data.data_en[7] = 0;

    /* 删除4 */
    slavelist_delby_loraid(host_msg->slave_list_head, 0x0d020004);

    /* 增加6 */
    slave_t s;
    s.lora_id = 0x0d020006;
   for(i=0;i<8;i++)
    {
        s.data_value[i] = 6000+i;
        s.data_alarm_value[i] = 600+i;
        s.data_en[i] = 1;
    }
    for(i=0;i<2;i++)
    {
        s.led_color[i] = 0x00ff00;
        s.relay_state[i] = 0;
    }
    s.buzzer_state[0] = 0;
    s.slave_state = SLAVE_STATE_NORMAL;
    s.mytimestamp = 0x01;
    slavelist_add(host_msg->slave_list_head, s);



    /* 从新打印 5 3 6 */
    slavelist_printf(host_msg->slave_list_head);
}

char * timestamp = "24-01-02 13:34:30";

void app_main(void)
{
    host_msg = (host_t*)malloc(sizeof(host_t));

    fun1();
    //fun2();

    strcpy(host_msg->curtimestamp,timestamp);

    //app_blufi_init();

    app_wifi_init();
    app_lora_init();
    

}