#include "lora.h"


#define TXD_PIN (GPIO_NUM_17)
#define RXD_PIN (GPIO_NUM_16)

// LORA_M0
#define LORA_M0_PIN         GPIO_NUM_18
// LORA_M1
#define LORA_M1_PIN         GPIO_NUM_19
// LORA_AUX
#define LORA_AUX_PIN        GPIO_NUM_5

#define LORA_GPIO_OUTPUT_PIN_SEL  (1ULL<<LORA_M0_PIN)|(1ULL<<LORA_M1_PIN)  // 配置GPIO_OUT位寄存器
#define LORA_GPIO_INPUT_PIN_SEL   (1ULL<<LORA_AUX_PIN)
#define LORA_M0(a)          gpio_set_level(LORA_M0_PIN,a)
#define LORA_M1(a)          gpio_set_level(LORA_M1_PIN,a)
#define READ_AUX            gpio_get_level(LORA_AUX_PIN)

#define LORA_HOST_ADD        0x0001
#define LORA_HOST_NETID      0x02
#define LORA_HOST_CH		 0x0d


uint8_t lora_mode_config(enum lora_mode mode)
{
    switch (mode)
    {
    case transferMode:
        LORA_M0(0);
        LORA_M1(0);
        break;
    case worMode:
        LORA_M0(1);
        LORA_M1(0);
        break;
    case configMode:
        LORA_M0(0);
        LORA_M1(1);
        break;
    case sleepMode:
        LORA_M0(1);
        LORA_M1(1);
        break;
    }
    vTaskDelay(200 / portTICK_PERIOD_MS);
    if (READ_AUX == 1)
        return 0;
    return 1;
}


// Setup UART buffered IO with event queue
const int uart_buffer_size = (1024 * 2);
QueueHandle_t uart_queue;

//uint8_t test_send[13] = {0xff,0xff,0x0d,0xff,0xfe,0xaa,0xa5,0xaf,0x00,0x00,0xff,0xfd,'\0'};


void lora_gpio_init()
{
    gpio_config_t io_conf;  // 定义一个gpio_config类型的结构体，下面的都算对其进行的配置

    io_conf.intr_type = GPIO_INTR_DISABLE;  // 禁止中断  
    io_conf.mode = GPIO_MODE_OUTPUT;            // 选择输出模式
    io_conf.pin_bit_mask = LORA_GPIO_OUTPUT_PIN_SEL; // 配置GPIO_OUT寄存器
    io_conf.pull_down_en = 0;                   // 禁止下拉
    io_conf.pull_up_en = 0;                     // 禁止上拉
    gpio_config(&io_conf);   

    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pin_bit_mask = LORA_GPIO_INPUT_PIN_SEL;
    io_conf.pull_down_en = GPIO_PULLDOWN_ENABLE;
    io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
    gpio_config(&io_conf);

    LORA_M0(0);
    LORA_M1(0);
}

void lora_uart_init(int baud) {
    const uart_config_t uart_config = {
        .baud_rate = baud,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    // We won't use a buffer for sending data.
    //uart_driver_install(UART_NUM_2, RX_BUF_SIZE * 2, 0, 0, NULL, 0);

    // Install UART driver using an event queue here
    ESP_ERROR_CHECK(uart_driver_install(UART_NUM_2, uart_buffer_size,0, 0, NULL, 0));
    uart_param_config(UART_NUM_2, &uart_config);
    uart_set_pin(UART_NUM_2, TXD_PIN, RXD_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
}

void uart_config(int baud)
{
    const uart_config_t uart_config = {
        .baud_rate = baud,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    uart_param_config(UART_NUM_2, &uart_config);

}


uint32_t lora_send_data(uint8_t* data,uint32_t len)
{
    //const int len = strlen((unsigned int *)data);
     int txBytes = uart_write_bytes(UART_NUM_2, data, len);
    //ESP_LOGI(logName, "Wrote %d bytes", txBytes);
    return txBytes;
}

void lora_reg_config(lora_reg reg)
{
    uint8_t i = 0;
    uint8_t send[10];
    send[0] = 0xc0;
    send[1] = 0x00;
    send[2] = 0x07;
    for(i = 0; i < 7; i++)
    {
        send[3+i] = reg.word[i];
    }

    lora_send_data(send,10);
}


void lora_host_config()
{
    lora_reg reg;
    char res[16];
    lora_mode_config(configMode);
    reg.value.ADDH = (LORA_HOST_ADD & 0xff00)>>8;
    reg.value.ADDL = LORA_HOST_ADD & 0x00ff;
    reg.value.NETID = LORA_HOST_NETID;
    reg.value.REG0 = 0xe2;  //0110 0011
    reg.value.REG1 = 0;
    reg.value.REG2 = LORA_HOST_CH;
    reg.value.REG3 = 0x40;  //定点传输

    uart_config(9600);
    lora_mode_config(configMode);
    vTaskDelay(100 / portTICK_PERIOD_MS);
    //C1 00 07 00 01 02 62 00 0d 00 
    lora_reg_config(reg);


    uart_read_bytes(UART_NUM_2, &res, 16, 100);
    printf("lora 配置接收：");
    for(int i=0;i<10;i++)
    {
         printf("%x ",res[i]);
    }
    printf("\n");


    vTaskDelay(100 / portTICK_PERIOD_MS);
    lora_mode_config(transferMode);
    uart_config(115200);
	vTaskDelay(1000 / portTICK_PERIOD_MS);


}


void lora_init(void)
{
    lora_uart_init(9600);
    lora_gpio_init();
    lora_host_config();
}