#include "app_lora.h"
#include "string.h"

QueueHandle_t lora_recv_queue;
QueueHandle_t lora_send_queue;




static void app_lora_rx_task(void *arg)
{
    uint8_t c = 0;
	uint8_t c_pre = 0;
	uint8_t isRec = pdFALSE;
	uint8_t *recv = NULL;
	uint8_t i = 0;

    uint8_t j;
    while (1) {
        uart_read_bytes(UART_NUM_2, &c, 1, portMAX_DELAY);
        //出现帧头 分两种 正在接收状态 非接收状态
        //出现帧尾 分两种 正在就收
        /* 没接收的时候出现了帧头 正确识别 开始接收 */
        if(c == LR_FRAME_HEAD_L && c_pre == LR_FRAME_HEAD_H && !isRec)
		{
			//判断为帧头
			isRec = pdTRUE;
			i = 0;
			recv = (uint8_t*)malloc(40 * sizeof(uint8_t)); //单位为字节
		}
        /* 接收的时候出现帧尾 正确数据 */
        else if(c == LR_FRAME_END_L && c_pre == LR_FRAME_END_H && isRec)
		{
			//判断为帧尾
			isRec = pdFALSE;
			recv[i-1] = '\0';
            for(j=0;j<i-1;j++)
                printf("%x ",recv[j]);
            printf("\n");
			i = 0;
			//收到尾部进行数据处理
            xQueueSend(lora_recv_queue,(void *)&recv,portMAX_DELAY);
            recv = NULL;
            //printf("free_heap_size = %ld\n", esp_get_free_heap_size());
		}
       
		else if(isRec && i < 32)
		{
            recv[i++] = c;
			
		}else
		{
            if(isRec)free(recv);
            recv = NULL;
			isRec = pdFALSE;
			i=0;
		}	
		/* 记录上一个c */
		c_pre = c;
    }
}


void lora_ask_cmd_parse(uint8_t *recv)
{
    uint32_t slave_loraid = recv[3];
    slave_loraid = slave_loraid << 8;
    slave_loraid |= HOST_NETID;
    slave_loraid = slave_loraid << 8;
    slave_loraid |= recv[1];
    slave_loraid = slave_loraid << 8;
    slave_loraid |= recv[2]; 
    slave_l* slavel;
    uint8_t code1 = recv[4];  //对应着是a1 a2 a3 或者d1 d2 d3
    uint8_t code2 = recv[5];  //对应着编号01 02 03 哪个传感器
    uint8_t *data = &recv[6]; //数据位开始
    uint8_t i;
    uint32_t tmp_data;

    cJSON* ask_json            = NULL;  //总的回应json
    cJSON* head_json           = NULL;  //头json 名为ask_query_head/名为ask_set_head 包含timestamp/loraid/code1/code2
    cJSON* results_json        = NULL;  //结果json 名为results
    cJSON* results_arr_item    = NULL;  //包含一个从机的数据信息 里面有loraid和数据
    cJSON* data_arr            = NULL;  //数据数组 

    //ESP_LOGI("","slave_loraid %lx",slave_loraid);
    //ESP_LOGI("","lora_query_ask_cmd_parse %x",recv[4]);
    slavel = slavelist_findby_loraid(host_msg->slave_list_head,slave_loraid);

    /* 如果没有就构造 */
    if(slavel == NULL)
    {
        printf("--------\n");
        /* 新建链表 */
        slave_t s;
        s.lora_id = slave_loraid;
        for(i=0;i<8;i++)
        {
            s.data_value[i] = 0;
            s.data_alarm_value[i] =0;
            s.data_en[i] = 0;
        }
        s.slave_state = SLAVE_STATE_NORMAL;
        slavelist_add(host_msg->slave_list_head, s);
        slavel = slavelist_findby_loraid(host_msg->slave_list_head,slave_loraid);
        if(slavel == NULL)return;
        printf("--------\n");
        //return ;
    }

    /* 接收某从机的回应后 更新时间戳 保持不掉线 */
    slavel->data.mytimestamp = host_msg->curmytimestamp;
    //状态保持正常
    slavel->data.slave_state = SLAVE_STATE_NORMAL;

    /* 如果是数据查询的回应 就更新到链表结构体里 不用回应上位机 */
    if(code1 == LR_FRAME_QUERY_DATA_VAL)
    {

        if(code2 > DATA_NUM)
        {
            for(i=0;i<DATA_NUM;i++)
            {
                slavel->data.data_value[i] = data[2*i];
                slavel->data.data_value[i] = slavel->data.data_value[i]<<8;
                slavel->data.data_value[i] |= data[2*i+1];
            }
        }
        else
        {
            //slave->data_alarm_value[recv[5]-1] = recv[6];
            slavel->data.data_value[code2-1] = data[0];
            slavel->data.data_value[code2-1] = slavel->data.data_value[code2-1]<<8;
            slavel->data.data_value[code2-1] |= data[1];
        }
        return ;
    }
    
    /* 需要构造json回应上位机 */
    data_arr = cJSON_CreateArray();

    switch(code1)
	{
        case LR_FRAME_SET_ALARM_VAL:
        case LR_FRAME_QUERY_ALARM_VAL:
            /* 8个警报数据 */
            if(code2 > DATA_NUM)
            {
                for(i=0;i<DATA_NUM;i++)
                {
                    slavel->data.data_alarm_value[i] = data[2*i];
                    slavel->data.data_alarm_value[i] = slavel->data.data_alarm_value[i]<<8;
                    slavel->data.data_alarm_value[i] |= data[2*i+1];

                    tmp_data = slavel->data.data_alarm_value[i];
                    cJSON_AddItemToArray(data_arr, cJSON_CreateNumber(tmp_data));    

                    //cJSON_AddItemToArray(data_arr, cJSON_CreateNumber(data[2*i]));
                    //cJSON_AddItemToArray(data_arr, cJSON_CreateNumber(data[2*i+1]));
                }
            }
            else
            {
                //slave->data_alarm_value[recv[5]-1] = recv[6];
                slavel->data.data_alarm_value[code2-1] = data[0];
                slavel->data.data_alarm_value[code2-1] = slavel->data.data_alarm_value[code2-1]<<8;
                slavel->data.data_alarm_value[code2-1] |= data[1];

                tmp_data = slavel->data.data_alarm_value[code2-1];
                cJSON_AddItemToArray(data_arr, cJSON_CreateNumber(tmp_data)); 

                //cJSON_AddItemToArray(data_arr, cJSON_CreateNumber(data[0]));
                //cJSON_AddItemToArray(data_arr, cJSON_CreateNumber(data[1]));
            }
            break;
        case LR_FRAME_SET_RELAY_STATE:
        case LR_FRAME_QUERY_RELAY_STATE:
            if(code2 > RELAY_NUM)
            {
                for(i=0;i<RELAY_NUM;i++)
                {
                    slavel->data.relay_state[i] = data[i];
                    cJSON_AddItemToArray(data_arr, cJSON_CreateNumber(data[i]));

                }
            }
            else
            {
                slavel->data.relay_state[code2-1] = data[0];
                cJSON_AddItemToArray(data_arr, cJSON_CreateNumber(data[0]));

            }
            break;
        case LR_FRAME_SET_LED_COLOR:
        case LR_FRAME_QUERY_LED_COLOR:
            if(code2 > LED_NUM)
            {
                for(i=0;i<LED_NUM;i++)
                {
                    slavel->data.led_color[i] = data[3*i];
                    slavel->data.led_color[i] = slavel->data.led_color[i]<<8;
                    slavel->data.led_color[i] |= data[3*i+1];
                    slavel->data.led_color[i] = slavel->data.led_color[i]<<8;
                    slavel->data.led_color[i] |= data[3*i+2];

                    tmp_data = slavel->data.led_color[i];
                    cJSON_AddItemToArray(data_arr, cJSON_CreateNumber(tmp_data)); 

                    //cJSON_AddItemToArray(data_arr, cJSON_CreateNumber(data[3*i]));
                    //cJSON_AddItemToArray(data_arr, cJSON_CreateNumber(data[3*i+1]));
                    //cJSON_AddItemToArray(data_arr, cJSON_CreateNumber(data[3*i+2]));
                }
            }
            else
            {
                slavel->data.led_color[code2-1] = data[0];
                slavel->data.led_color[code2-1] = slavel->data.led_color[code2-1]<<8;
                slavel->data.led_color[code2-1] |= data[1];
                slavel->data.led_color[code2-1] = slavel->data.led_color[code2-1]<<8;
                slavel->data.led_color[code2-1] |= data[2];

                tmp_data = slavel->data.led_color[code2-1];
                cJSON_AddItemToArray(data_arr, cJSON_CreateNumber(tmp_data)); 

                //cJSON_AddItemToArray(data_arr, cJSON_CreateNumber(data[0]));
                //cJSON_AddItemToArray(data_arr, cJSON_CreateNumber(data[1]));
                //cJSON_AddItemToArray(data_arr, cJSON_CreateNumber(data[2]));

            }
            break;
        case LR_FRAME_SET_BUZZER_STATE:
        case LR_FRAME_QUERY_BUZZER_STATE:
            if(code2 > BUZZER_NUM)
            {
                for(i=0;i<BUZZER_NUM;i++)
                {
                    slavel->data.buzzer_state[i] = data[i];
                    cJSON_AddItemToArray(data_arr, cJSON_CreateNumber(data[i]));
                }
            }
            else
            {
                slavel->data.buzzer_state[code2-1] = data[0];
                cJSON_AddItemToArray(data_arr, cJSON_CreateNumber(data[0]));
            }

            break;
        case LR_FRAME_SET_DATA_ENABLE:
            if(code2 > DATA_NUM)
            {
                for(i=0;i<DATA_NUM;i++)
                {
                    slavel->data.data_en[i] = data[i];
                    cJSON_AddItemToArray(data_arr, cJSON_CreateNumber(data[i]));
                }
            }
            else
            {
                slavel->data.data_en[code2-1] = data[0];
                cJSON_AddItemToArray(data_arr, cJSON_CreateNumber(data[0]));
            }
            break;
        default:break;
    }


    /* 收到查询/设置命令的回应要形成json数组回应上位机 */
    ask_json = cJSON_CreateObject();
    head_json = cJSON_CreateObject();
    results_json = cJSON_CreateArray();

    if(*recv == LR_FRAME_ASK_QUERY)
    {
        /* 给总的回应json增加 "jsonid":"ask_query"*/
        cJSON_AddStringToObject(ask_json, "jsonid", "ask_query");
        /* 将ask_query_head增加到总的回应json ask_json中 */
        cJSON_AddItemToObject(ask_json,"ask_query_head", head_json);
    }
    else if(*recv == LR_FRAME_ASK_SET)
    {
        /* 给总的回应json增加 "jsonid":"ask_set"*/
        cJSON_AddStringToObject(ask_json, "jsonid", "ask_set");
        /* 将ask_query_head增加到总的回应json ask_json中 */
        cJSON_AddItemToObject(ask_json,"ask_set_head", head_json);
    }

    /* 给名为ask_json 增加子json  时间戳/loraid/code1/code2 */
    cJSON_AddStringToObject(head_json, "timestamp",host_msg->curtimestamp);
    cJSON_AddNumberToObject(head_json, "loraid", slave_loraid);
    cJSON_AddNumberToObject(head_json, "code1", code1);
    cJSON_AddNumberToObject(head_json, "code2", code2);
    
    /* 给总的回应json增加子results json */
    cJSON_AddItemToObject(ask_json, "results", results_json);
    
    results_arr_item = cJSON_CreateObject();
    //data_arr = cJSON_CreateArray();
    /* 给results增加结果 */
    cJSON_AddNumberToObject(results_arr_item,"loraid", slave_loraid);
    cJSON_AddItemToObject(results_arr_item, "data", data_arr);
    cJSON_AddItemToArray(results_json, results_arr_item);


    xQueueSend(wifi_send_queue,(void *)&ask_json,portMAX_DELAY);

}



void app_lora_recv_data_parse(uint8_t *recv)
{
	/* 查询命令/查询命令的回应 */
	if(*recv == LR_FRAME_ASK_QUERY || *recv == LR_FRAME_ASK_SET)
	{
		//printf("%s",recv);
		lora_ask_cmd_parse(recv);
        
	}
	/* 其他 */
	else
	{
		
	}
	//slavelist_printf(host_msg->slave_list_head);
}



/* lora接收任务 */
static void app_lora_recv_data_parse_task(void *arg)
{
    uint8_t * lora_recv;
    uint8_t i;
    while(1)
    {
        if(xQueueReceive( lora_recv_queue, (void *)&lora_recv, portMAX_DELAY ) == pdPASS)
        {
            //for(i=0;i<6;i++)
                //ESP_LOGI("","task %x",lora_recv[i]);
            app_lora_recv_data_parse(lora_recv);
            free(lora_recv);
        }  
    }

}

/* lora发送任务 */
static void app_lora_send_data_parse_task(void *arg)
{
    uint8_t * lora_send;
    uint8_t len = 0;
    while(1)
    {
        if(xQueueReceive( lora_send_queue, (void *)&lora_send, portMAX_DELAY ) == pdPASS)
        {
            if(lora_send != NULL)
            {
                vTaskDelay(200 / portTICK_PERIOD_MS);
                len = *lora_send;
			    lora_send = lora_send - len;
			    lora_send_data(lora_send,len);

                printf("lora 发送：");
                for(int i=0;i<len;i++)
                {
                    printf("%x ",lora_send[i]);
                }
                printf("\n");
			    free(lora_send);
            }  
        }
    }

}


void app_lora_send_query_data_task(void *arg)
{
    uint8_t i;
    uint8_t* lora_send;
    uint8_t* lora_send_start;
    while(1)
    {
        lora_send = (uint8_t*)malloc(100 * sizeof(uint8_t));
        lora_send_start = lora_send;
        if (lora_send)
        {
            arr_add_data(lora_send,0xff);
            arr_add_data(lora_send,0xff);
            arr_add_data(lora_send,0x0d);
            arr_add_data(lora_send,LR_FRAME_HEAD_H);
            arr_add_data(lora_send,LR_FRAME_HEAD_L);
            arr_add_data(lora_send,LR_FRAME_QUERY);
            arr_add_data(lora_send,LR_FRAME_QUERY_DATA_VAL);
            arr_add_data(lora_send,0xaf);
            arr_add_data(lora_send,crc16_l);
            arr_add_data(lora_send,crc16_h);
            arr_add_data(lora_send,LR_FRAME_END_H);
            arr_add_data(lora_send,LR_FRAME_END_L);

            arr_add_data(lora_send,lora_send-lora_send_start);
            lora_send --;
            
            xQueueSend(lora_send_queue,(void *)&lora_send,portMAX_DELAY);
           // for(int i=0;i<)
            //printf("%x ",lora_send[i]);
        }
        //printf("free_heap_size = %ld\n", esp_get_free_heap_size());
        


        vTaskDelay(3000 / portTICK_PERIOD_MS);
    }

}

void app_lora_descon_task(void *arg)
{

    slave_l* p ;
    while(1)
    {
        p = host_msg->slave_list_head->next;
        if(p!=NULL)
        {
            /* 当前时间戳增加 */
            host_msg->curmytimestamp ++;
            printf("主机时间戳%lx\n",host_msg->curmytimestamp);
            //遍历从机对时间戳判断
            while(p)
            {
                if(host_msg->curmytimestamp - p->data.mytimestamp > 3 )
                {
                    //printf("有从机掉线 %lx\n",p->data.lora_id);
                    p->data.slave_state = SLAVE_STATE_DECON;
                }

                p = p->next;
            }
        }
        
        //slavelist_printf(host_msg->slave_list_head);
        vTaskDelay(4000 / portTICK_PERIOD_MS);
    }

}

void app_lora_init(void)
{
    lora_init();

    lora_send_queue = xQueueCreate( JSON_QUEUE_LEN, sizeof( uint8_t* ) );
    lora_recv_queue = xQueueCreate( JSON_QUEUE_LEN, sizeof( uint8_t* ) );

    xTaskCreate(app_lora_rx_task, "lora_rx_task", 1024*2, NULL, 15, NULL);
    xTaskCreate(app_lora_recv_data_parse_task, "app_lora_recv_data_parse_task", 1024*2, NULL, 15, NULL);
    xTaskCreate(app_lora_send_data_parse_task, "app_lora_send_data_parse_task", 1024*2, NULL, 15, NULL);


    xTaskCreate(app_lora_send_query_data_task, "app_lora_send_query_data_task", 1024*2, NULL, 15, NULL);
    xTaskCreate(app_lora_descon_task, "app_lora_descon_task", 1024*2, NULL, 15, NULL);
    
}
