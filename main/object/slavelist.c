#include <stdio.h>
#include <stdlib.h>
#include "slavelist.h"
#include "myconfig.h"





void slave_copy(slave_t* slave1, slave_t slave2)
{
    uint8_t i;
    slave1->lora_id = slave2.lora_id;
    for (i = 0; i < DATA_NUM; i++)
    {
        slave1->data_en[i] = slave2.data_en[i];
        slave1->data_alarm_value[i] = slave2.data_alarm_value[i];
        slave1->data_value[i] = slave2.data_value[i];
    }
    for (i = 0; i < RELAY_NUM; i++)
    {
        slave1->relay_state[i] = slave2.relay_state[i];
    }
    for (i = 0; i < LED_NUM; i++)
    {
        slave1->led_color[i] = slave2.led_color[i];
    }
    for (i = 0; i < BUZZER_NUM; i++)
    {
        slave1->buzzer_state[i] = slave2.buzzer_state[i];
    }
    slave1->slave_state = slave2.slave_state;
    slave1->mytimestamp = slave2.mytimestamp;
}


// @brief: 初始化从机链表，表头的数据信息为主机的id号
// @param: void
// @ret: 返回初始化链表头的地址
// @birth:
slave_l* slavelist_init(void)
{
    slave_l *head = (slave_l*)malloc(sizeof(slave_l));
    if (head == NULL)return NULL;
    head->data.lora_id = HOST_LORA_ID;
    head->next = NULL;
    return head;
}

// @brief: 默认头插,将数据插到头部
// @param: @head链表头部 @slave_t从机信息结构体
// @ret:   成功返回SLAVE_OK
// @birth:
LIST_STATE slavelist_add(slave_l* head, slave_t slave)
{
    //head->next = NULL;
    slave_l* sl = (slave_l*)malloc(sizeof(slave_l));
    if (sl == NULL) return SLAVE_ERR;
    slave_copy(&sl->data, slave);
    sl->next = head->next;
    head->next = sl;

    return SLAVE_OK;
}

// @brief: 根据唯一loraid查找链表
// @param: @head链表头,@loraid
// @ret: 
// @birth:
slave_l* slavelist_findby_loraid(slave_l* head,uint32_t loraid)
{
    if (loraid == HOST_LORA_ID) return head;
    slave_l* p = head->next;
    while (p)
    {
        if (p->data.lora_id == loraid) return p;//找到指定元素，返回地址
        p = p->next;//尾指针后移
    }
    return NULL;//遍历完成仍未找到返回null
}

// @brief: 根据唯一loraid删除链表
// @param:  @head链表头,@loraid
// @ret: 
// @birth:
LIST_STATE slavelist_delby_loraid(slave_l* head, uint32_t loraid)
{
    if (loraid == HOST_LORA_ID) return SLAVE_ERR;
    slave_l* p = head->next;
    slave_l* pr = head;
    while (p)
    {
        if (p->data.lora_id == loraid)
        {
            pr->next = p->next;
            free(p);
            return SLAVE_OK;
        }
        pr = p;
        p = p->next;//尾指针后移
    }
    return SLAVE_ERR;//遍历完成仍未找到返回SLAVE_ERR
}


void slavelist_printf_loraid(slave_l* head)
{
    slave_l* p = head;
    while (p)
    {
        ESP_LOGI("","%lx",p->data.lora_id);
        p = p->next;
    }
}

void slavelist_printf(slave_l* head)
{
    slave_l* p = head;
    uint8_t i;
    uint8_t j;
    while (p)
    {
        printf("-----------------------------------\n");
        printf("lora id: %lx\n",p->data.lora_id);

        printf("data_en:");
        for(i=0;i<8;i++)
        {
            printf("%x ",p->data.data_en[i]);
        }
        printf("\n");
        
        printf("data_alarm_value:");
        for(i=0;i<8;i++)
        {
            printf("%x ",p->data.data_alarm_value[i]);
        }
        printf("\n");

        printf("data_value:");
        for(i=0;i<8;i++)
        {
            printf("%x ",p->data.data_value[i]);
        }
        printf("\n");

        printf("relay_state:");
        for(i=0;i<2;i++)
        {
            printf("%x ",p->data.relay_state[i]);
        }
        printf("\n");

        printf("led_color:");
        for(i=0;i<2;i++)
        {
            printf("%lx ",p->data.led_color[i]);
        }
        printf("\n");

        printf("buzzer_state:");
        for(i=0;i<1;i++)
        {
            printf("%x ",p->data.buzzer_state[i]);
        }
        printf("\n");

        printf("slave_state %x \n",p->data.slave_state);
        printf("mytimestamp %lx \n",p->data.mytimestamp);

        p = p->next;
    }
}
