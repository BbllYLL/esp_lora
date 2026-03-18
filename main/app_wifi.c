#include "app_wifi.h"
#include "wifi.h"
#include "string.h"
#include "cJSON.h"

static const char *TAG = "MQTT_EXAMPLE";

/*Broker Address：${YourProductKey}.iot-as-mqtt.${YourRegionId}.aliyuncs.com*/
#define   Aliyun_host       "iot-06z00ilhuzt6xf8.mqtt.iothub.aliyuncs.com"
#define   Aliyun_port       1883
/*Client ID：     ${ClientID}|securemode=${Mode},signmethod=${SignMethod}|*/
#define   Aliyun_client_id  "ibhf3EqSsZh.ESP32|securemode=2,signmethod=hmacsha256,timestamp=1703150896179|"
/*User Name：     ${DeviceName}&${ProductKey}*/
#define   Aliyun_username   "ESP32&ibhf3EqSsZh"
/*使用官网 MQTT_Password 工具生成*/
#define   Aliyun_password   "956a293d775ea22214e40af5c236c4ac98736aba12008117fe2ccd8b4245654c"

#define   AliyunSubscribeTopic     "/ibhf3EqSsZh/ESP32/user/ESP32recv"

#define   AliyunPublishTopic     "/ibhf3EqSsZh/ESP32/user/ESP32send"


esp_mqtt_client_handle_t client;

QueueHandle_t wifi_recv_queue;
QueueHandle_t wifi_send_queue;

static void app_wifi_mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    ESP_LOGD(TAG, "Event dispatched from event loop base=%s, event_id=%" PRIi32 "", base, event_id);
    esp_mqtt_event_handle_t event = event_data;
    esp_mqtt_client_handle_t client = event->client;
    int msg_id;
    switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_CONNECTED:
        //订阅主题
        msg_id = esp_mqtt_client_subscribe(client, AliyunSubscribeTopic, 0);
        ESP_LOGI(TAG, "sent subscribe successful, msg_id=%d", msg_id);
        break;
    case MQTT_EVENT_DISCONNECTED:
        break;

    case MQTT_EVENT_SUBSCRIBED:
        break;
    case MQTT_EVENT_UNSUBSCRIBED:
        break;
    case MQTT_EVENT_PUBLISHED:
        ESP_LOGI(TAG, "MQTT_EVENT_PUBLISHED, msg_id=%d", event->msg_id);
        break;
    case MQTT_EVENT_DATA:
        ESP_LOGI(TAG, "MQTT_EVENT_DATA");
        /*
        printf("topic_len = %d\r\n", event->topic_len);
        printf("data_len = %d\r\n", event->data_len);
        printf("str = %.*s\r\n", event->data_len,event->data);
        printf("数据地址%p\r\n",event->data);
        */
        cJSON* recv_json = cJSON_Parse(event->data);
        printf("free_heap_size = %ld\n", esp_get_free_heap_size());
        
        /* 这里队列传递的是指针的地址 */
        xQueueSend(wifi_recv_queue,(void *)&recv_json,portMAX_DELAY);
        //vTaskDelay(1000 / portTICK_PERIOD_MS);
        break;
    case MQTT_EVENT_ERROR:
        break;
    default:
        ESP_LOGI(TAG, "Other event id:%d", event->event_id);
        break;
    }
}


 void app_wifi_mqtt_app_start(void)
{
    esp_mqtt_client_config_t mqtt_cfg = {
		.broker.address.hostname = Aliyun_host,
		.broker.address.port = Aliyun_port,
        .broker.address.transport = MQTT_TRANSPORT_OVER_TCP,
		.credentials.client_id = Aliyun_client_id,
		.credentials.username = Aliyun_username,
		.credentials.authentication.password = Aliyun_password,

    };

    client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, app_wifi_mqtt_event_handler, client);
    esp_mqtt_client_start(client);
}


cJSON* search_slave_data_to_json(cJSON* main_json)
{
    /* 通过query_head得到lora id */
    cJSON* loraid_json = cJSON_GetObjectItem(main_json, "loraid");
    uint32_t loraid = loraid_json->valueint;

    /* host_msg得到从机链表开始查阅 */
    slave_l* p = host_msg->slave_list_head->next;
    if(p == NULL)return NULL;//如果从机链表是空的就退出

    uint8_t i;
    cJSON* ask_query_json      = NULL;  //总的回应json
    cJSON* head_json           = NULL;  //头json 名为ask_query_head 包含timestamp/loraid/code1/code2
    cJSON* results_json        = NULL;  //结果json 名为results
    cJSON* results_arr_item    = NULL;  //包含一个从机的数据信息 里面有loraid和数据
    cJSON* data_arr            = NULL;  //数据数组 一个从机的8个传感器数据

    ask_query_json = cJSON_CreateObject();
    head_json = cJSON_CreateObject();
    results_json = cJSON_CreateArray();

    /* 给总的回应json增加 "jsonid":"ask_query"*/
    cJSON_AddStringToObject(ask_query_json, "jsonid", "ask_query");

    /* 给名为ask_query_head 增加子json 时间戳/loraid/code1/code2 */
    cJSON_AddStringToObject(head_json, "timestamp",cJSON_GetObjectItem(main_json, "timestamp")->valuestring);
    cJSON_AddNumberToObject(head_json, "loraid", cJSON_GetObjectItem(main_json, "loraid")->valueint);
    cJSON_AddNumberToObject(head_json, "code1", cJSON_GetObjectItem(main_json, "code1")->valueint);
    cJSON_AddNumberToObject(head_json, "code2", cJSON_GetObjectItem(main_json, "code2")->valueint);
    /* 将ask_query_head增加到总的回应json ask_query_json中 */
    cJSON_AddItemToObject(ask_query_json,"ask_query_head", head_json);

    /* 给总的回应json增加子results json */
    cJSON_AddItemToObject(ask_query_json, "results", results_json);


    if ((loraid & 0x0000ffff)== 0xffff)
    {
        //printf("遍历全部");
        while (p)
        {
            if(p->data.slave_state == SLAVE_STATE_NORMAL)
            {
                results_arr_item = cJSON_CreateObject();
                data_arr = cJSON_CreateArray();
                /* */
                cJSON_AddNumberToObject(results_arr_item,"loraid", p->data.lora_id);
                cJSON_AddItemToObject(results_arr_item, "data", data_arr);

                /* 给子results json数组 增加一个无名json 有多少个从机就增加多少个 子无名json包含上面的loraid和data */
                cJSON_AddItemToArray(results_json, results_arr_item);
                
                for (i = 0; i < 8; i++)
                {
                    /* 给data_arr增加数组里的数据 */
                    cJSON_AddItemToArray(data_arr, cJSON_CreateNumber(p->data.data_value[i]));
                }
            }
            p = p->next;
        }
    }
    else
    {
        /* 查找某个id */

    }
    //printf("数组大小为%d\n",cJSON_GetArraySize(results_json));
    //char *str = cJSON_Print(ask_query_json);
    //printf("%s\n", str);
    return ask_query_json;
}



void query_json_parse(cJSON* root_json)
{
    /* main_json为query_head 根据通讯协议表可以看到 */
    cJSON* main_json = cJSON_GetObjectItem(root_json, "query_head");
    cJSON* loraid_json = cJSON_GetObjectItem(main_json, "loraid");
    cJSON* code1_json = cJSON_GetObjectItem(main_json, "code1");
    cJSON* code2_json = cJSON_GetObjectItem(main_json, "code2");

    //时间戳
    cJSON* timestamp = cJSON_GetObjectItem(main_json, "timestamp");
    strcpy(host_msg->curtimestamp,timestamp);


    uint32_t loraid = loraid_json->valueint;

    /* 如果是查询传感器数据命令就直接读链表 不是就通知lora去查询 */
    if (code1_json->valueint != LR_FRAME_QUERY_DATA_VAL)
    {
        /* 通知lora去查询 */
        uint8_t* lora_send = (uint8_t*)malloc(32 * sizeof(uint8_t));
        uint8_t* lora_send_start = lora_send;
        if (!lora_send)return;
        arr_add_data(lora_send,(loraid & 0x0000ff00) >> 8);
        arr_add_data(lora_send,(loraid & 0x000000ff));
        arr_add_data(lora_send,(loraid & 0xff000000)>>24);
        arr_add_data(lora_send,LR_FRAME_HEAD_H);
        arr_add_data(lora_send,LR_FRAME_HEAD_L);
        arr_add_data(lora_send,LR_FRAME_QUERY);
        arr_add_data(lora_send,code1_json->valueint);
        arr_add_data(lora_send,code2_json->valueint);
        arr_add_data(lora_send,crc16_l);
        arr_add_data(lora_send,crc16_h);
        arr_add_data(lora_send,LR_FRAME_END_H);
        arr_add_data(lora_send,LR_FRAME_END_L);
        arr_add_data(lora_send,lora_send-lora_send_start);
        lora_send --;
        xQueueSend(lora_send_queue,(void *)&lora_send,portMAX_DELAY);
    }
    else
    {
        /* 直接查阅数据 把query_head传进去 */
        cJSON* send_json = search_slave_data_to_json(main_json);
        if(send_json!=NULL)
            xQueueSend(wifi_send_queue,(void *)&send_json,portMAX_DELAY);
    }
}

void set_json_parse(cJSON* root_json)
{
    uint8_t value_arr_size;
    uint16_t alarm_val;
    uint32_t led_col;
    uint8_t i;
    cJSON* main_json = cJSON_GetObjectItem(root_json, "set_head");
    cJSON* loraid_json = cJSON_GetObjectItem(main_json, "loraid");
    cJSON* code1_json = cJSON_GetObjectItem(main_json, "code1");
    cJSON* code2_json = cJSON_GetObjectItem(main_json, "code2");
    //"value":[0,1,0,1,0,0,1,1]
    cJSON* value_json = cJSON_GetObjectItem(main_json, "value");
    
    cJSON* timestamp = cJSON_GetObjectItem(main_json, "timestamp");
    strcpy(host_msg->curtimestamp,timestamp);

    value_arr_size = cJSON_GetArraySize(value_json);
    cJSON* arr_item;

    uint32_t loraid = loraid_json->valueint;
    /* 通知lora去发送设置命令 */
    uint8_t* lora_send = (uint8_t*)malloc(32 * sizeof(uint8_t));
    uint8_t* lora_send_start = lora_send;
    if (!lora_send)return;
    arr_add_data(lora_send,(loraid & 0x0000ff00) >> 8);
    arr_add_data(lora_send,(loraid & 0x000000ff));
    arr_add_data(lora_send,(loraid & 0xff000000)>>24);
    arr_add_data(lora_send,LR_FRAME_HEAD_H);
    arr_add_data(lora_send,LR_FRAME_HEAD_L);
    arr_add_data(lora_send,LR_FRAME_SET);
    arr_add_data(lora_send,code1_json->valueint);
    arr_add_data(lora_send,code2_json->valueint);
    for(i = 0;i<value_arr_size;i++)
    {
        if(code1_json->valueint == LR_FRAME_SET_ALARM_VAL)
        {
            alarm_val = cJSON_GetArrayItem(value_json, i)->valueint;
            arr_add_data(lora_send,alarm_val>>8);
            arr_add_data(lora_send,alarm_val & 0x00ff);
        }
        else if(code1_json->valueint == LR_FRAME_SET_LED_COLOR)
        {
            led_col = cJSON_GetArrayItem(value_json, i)->valueint;
            arr_add_data(lora_send,led_col>>16);
            arr_add_data(lora_send,(led_col & 0x00ffff)>>8);
            arr_add_data(lora_send,(led_col & 0x0000ff));
        }
        else{
            arr_add_data(lora_send,cJSON_GetArrayItem(value_json, i)->valueint);
        }
        

    }
    arr_add_data(lora_send,crc16_l);
    arr_add_data(lora_send,crc16_h);
    arr_add_data(lora_send,LR_FRAME_END_H);
    arr_add_data(lora_send,LR_FRAME_END_L);
    arr_add_data(lora_send,lora_send-lora_send_start);
    lora_send --;
    xQueueSend(lora_send_queue,(void *)&lora_send,portMAX_DELAY);
}


/* mqtt接收任务 */
static void app_wifi_recv_data_parse_task(void *arg)
{
    cJSON* recv_json =NULL;
    cJSON* jsonid = NULL;
    while (1) 
    {
        if(xQueueReceive( wifi_recv_queue, (void *)&recv_json, portMAX_DELAY ) == pdPASS)
        {
            jsonid = cJSON_GetObjectItem(recv_json, JSON_HEAD_ID);

            if(jsonid != NULL)
            {


                //printf("%s\n", jsonid->valuestring);
                if (!strcmp(jsonid->valuestring, JSON_HEAD_ID_QUERY))
                {
                    //printf("query");
                    query_json_parse(recv_json);
                }
                else if (!strcmp(jsonid->valuestring, JSON_HEAD_ID_SET))
                {
                    //printf("settings");
                    set_json_parse(recv_json);
                }
                else
                {

                }
            }
            
            cJSON_Delete(recv_json);
            //printf("删除后 接受的json addr %p",recv_json);
        }

    }
}

/* mqtt发送任务 */
static void app_wifi_send_data_parse_task(void *arg)
{
    cJSON* send_json = NULL;
    char * str;
    while(1)
    {
        if(xQueueReceive( wifi_send_queue, (void *)&send_json, portMAX_DELAY ) == pdPASS)
        {
            
           if(send_json != NULL)
           {
                
                //printf("json NULL\r\n");
                str = cJSON_PrintUnformatted(send_json);
                printf("app_wifi_send_data_parse_task json \n %s\n",str);
                esp_mqtt_client_publish(client,AliyunPublishTopic,str,strlen(str),0,0);
                free(str);
           }
           cJSON_Delete(send_json);
        }
    }
}



void app_wifi_init(void)
{

    wifi_recv_queue = xQueueCreate( JSON_QUEUE_LEN, sizeof( cJSON* ) );
    wifi_send_queue = xQueueCreate( JSON_QUEUE_LEN, sizeof( cJSON* ) );

    mywifi_init();

    vTaskDelay(2000 / portTICK_PERIOD_MS);
    app_wifi_mqtt_app_start();

    

    vTaskDelay(500 / portTICK_PERIOD_MS);
    xTaskCreate(app_wifi_recv_data_parse_task, "app_wifi_recv_data_parse_task", 1024*2, NULL, 15, NULL);
    xTaskCreate(app_wifi_send_data_parse_task, "app_wifi_send_data_parse_task", 1024*2, NULL, 15, NULL);

    //esp_mqtt_client_publish(client,AliyunPublishTopic,str,strlen(str),0,0);
}


/* 
 * app_wifi有两个主要任务： 1 mqtt发送任务      2 mqtt接收任务
 * 1 mqtt发送任务：发送上位机所需要的json。主要是查询json/设置json的应答，或者来自从机的紧急命令。
 * 
 * 2 mqtt接收任务：接收上位机的json并进行解析处理。
 * 2.1 query_json_parse来自上位机的查询json命令处理。
 * 2.1.1 code1 == LR_FRAME_QUERY_DATA_VAL 为查询传感器data，直接查询当前slave_list表即可做出应答。
 * 2.1.2 code1 != LR_FRAME_QUERY_DATA_VAL 为其他查询，比如继电器/蜂鸣器状态，需要主机向从机发送查询命令然后再回应。
 * 2.2 set_json_parse来自上位机的设置json命令处理。
 * 
 * 
 * 注意：只有查询传感器data命令才能查询所有从机。而其他查询和设置命令，只能对应某个从机。
 * 
 * 
 */