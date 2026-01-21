#include <stdio.h>
#include <string.h>
#include <xil_io.h>
#include <xstatus.h>
#include <xuartps_hw.h>
#include "platform.h"
#include "xil_printf.h"
#include "xparameters.h"
#include "sleep.h"
#include "xuartps.h"
#include "xspi.h"

//HTML Template
const char HTML_TEMPLATE[] = 
    "<!DOCTYPE html><html><head><meta charset=\"UTF-8\">"
    "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
    "<meta http-equiv=\"refresh\" content=\"5\">"
    "<title>ALS Sensor Data</title>"
    "<style>"
        "body { font-family: Arial, sans-serif; background-color: #f4f4f9; color: #333; text-align: center; padding-top: 50px; transition: 0.5s; }"
        ".container { background: #fff; padding: 30px; border-radius: 15px; box-shadow: 0 4px 15px rgba(0,0,0,0.2); display: inline-block; min-width: 300px; border-top: 10px solid; }"
        "h1 { margin-top: 0; }"
        ".dark { border-color: #2c3e50; background-color: #ecf0f1; }"
        ".normal { border-color: #f1c40f; background-color: #fffde7; }"
        ".bright { border-color: #e67e22; background-color: #fff3e0; }"
        "strong { color: #2ecc71; font-size: 1.5em; }"
    "</style></head>"
    "<body><div class=\"container %s\">" 
    "<h1>ALS Status</h1>"
    "<p>Light Intensity: <strong>%d %%</strong></p>"
    "<p>System Status: <strong>%s</strong></p>"
    "<hr><p style=\"font-size: 0.8em; color: #7f8c8d;\">Raw Value: %d | Sample: %u</p>"
    "</div></body></html>";


#define SPI_DEVICE_ID 0

//Uart 0 and Uart 1 defines
#ifndef SDT
#define UART_0_DEVICE_ID        XPAR_XUARTPS_0_DEVICE_ID
#define UART_1_DEVICE_ID        XPAR_XUARTPS_1_DEVICE_ID
#else
#define UART_0_DEVICE_ID        XPAR_XUARTPS_0_BASEADDR
#define UART_1_DEVICE_ID        XPAR_XUARTPS_1_BASEADDR
#endif


#define UART_BAUDRATE 115200
#define MAX_PACKET_SIZE 64
#define BUFFER_SIZE 2048


//SPI ALS defines
#define SPI_DEVICE_ID 0
#define SPI_SS_MASK     0x01

XUartPs Uart0Instance;  //esp
XUartPs Uart1Instance;  //pc
XSpi    SpiInstance;   // Pmod ALS

static u32 latest_sample = 0;
static u8 latest_light_raw = 0;
static u8 latest_light_percent = 0;
static char latest_status[16] = "UNKNOWN";

char receiveBuffer[BUFFER_SIZE];
char sendBuffer[BUFFER_SIZE];


//SPI FUNCTIONS
int initialize_spi(void)
{
    XSpi_Config *Cfg;
    int Status;

    Cfg = XSpi_LookupConfig(SPI_DEVICE_ID);
    if (!Cfg) return XST_FAILURE;

    Status = XSpi_CfgInitialize(&SpiInstance, Cfg, Cfg->BaseAddress);
    if (Status != XST_SUCCESS) return Status;

    XSpi_Reset(&SpiInstance);

    XSpi_SetOptions(&SpiInstance,
        XSP_MASTER_OPTION | XSP_MANUAL_SSELECT_OPTION);

    XSpi_Start(&SpiInstance);
    XSpi_IntrGlobalDisable(&SpiInstance);
    XSpi_SetSlaveSelect(&SpiInstance, 0);

    return XST_SUCCESS;
}


u16 read_als(void)
{
    u8 tx[2] = {0x00, 0x00};
    u8 rx[2] = {0x00, 0x00};

    XSpi_SetSlaveSelect(&SpiInstance, SPI_SS_MASK);
    XSpi_Transfer(&SpiInstance, tx, rx, 2);
    XSpi_SetSlaveSelect(&SpiInstance, 0);

    u16 word = ((u16)rx[0] << 8) | rx[1];
    return (word >> 4) & 0x0FFF;
}

//clear the buffer before sending cpmmand
void clear_buffer_esp() {
    u8 dummy;
    while (XUartPs_Recv(&Uart0Instance, &dummy, 1));
}


int initialize_uart0(void){
    XUartPs_Config *Config = XUartPs_LookupConfig(UART_0_DEVICE_ID);
    if (NULL == Config) {
        return XST_FAILURE;
    }

    int Status = XUartPs_CfgInitialize(&Uart0Instance, Config, Config->BaseAddress);
    if(Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    XUartPs_SetBaudRate(&Uart0Instance, UART_BAUDRATE);
    return XST_SUCCESS;
}

int initialize_uart1(void){
    XUartPs_Config *Config = XUartPs_LookupConfig(UART_1_DEVICE_ID);
    if (NULL == Config) {
        return XST_FAILURE;
    }
    int Status = XUartPs_CfgInitialize(&Uart1Instance, Config, Config->BaseAddress);
    if(Status != XST_SUCCESS){ 
        return XST_FAILURE;
    }
    XUartPs_SetBaudRate(&Uart1Instance, UART_BAUDRATE);
    return XST_SUCCESS;
}


void uart0_send(const char* data) {
    int len = strlen(data);
    int sent = 0;
    while (sent < len) {
        int chunk_size = (len - sent > MAX_PACKET_SIZE) ? MAX_PACKET_SIZE : (len - sent);

        for (int i = 0; i < chunk_size; i++) {
            while (XUartPs_IsTransmitFull(Uart0Instance.Config.BaseAddress));
            XUartPs_SendByte(Uart0Instance.Config.BaseAddress, data[sent + i]);
        }
        sent += chunk_size;
        usleep(1000); 
    }
}


void send_command_esp(const char* cmd) {
    clear_buffer_esp();
    xil_printf("[PC DEBUG] Sending: %s\r\n", cmd);
    uart0_send(cmd);
    uart0_send("\r\n");
    usleep(100000); 
}

void read_esp_response(int delay_ms) {
    usleep(delay_ms * 1000);
    u32 receivedData = XUartPs_Recv(&Uart0Instance, (u8*)receiveBuffer, BUFFER_SIZE - 1);
    
    if (receivedData > 0) {
        receiveBuffer[receivedData] = '\0';
        xil_printf("[ESP RESPONSE]: %s\r\n", receiveBuffer);
    }else{
        xil_printf("[ESP RESPONSE]: ERROR");
    }
}


void esp_config() {
    send_command_esp("AT+RST");
    read_esp_response(20000);
    
    send_command_esp("AT+CWMODE=3");
    read_esp_response(10000);
    
    send_command_esp("AT+CWSAP=\"ALS_Sensor_IoT\",\"sensor1234\",11,3");
    read_esp_response(10000);
    
    send_command_esp("AT+CIPMUX=1");
    read_esp_response(10000);
    
    send_command_esp("AT+CIPSERVER=1,80");
    read_esp_response(10000);
    
    xil_printf("ESP Configured! Go to: IP: 192.168.4.1\r\n");
}

static int active_connection_id = -1;

int check_http_request() {
    u32 bytes = XUartPs_Recv(&Uart0Instance, (u8*)receiveBuffer, BUFFER_SIZE - 1);
    
    if (bytes > 0) {
        receiveBuffer[bytes] = '\0';
        
        char *ipd_pos = strstr(receiveBuffer, "+IPD,");
        
        if (ipd_pos != NULL) {
            if (sscanf(ipd_pos, "+IPD,%d", &active_connection_id) == 1) {
                if (strstr(receiveBuffer, "GET") != NULL) {
                    return 1; 
                }
            }
        }
    }
    return 0;
}

void send_html_page() {
    char page_buffer[BUFFER_SIZE];
    char color_class[16];
    char cmd[64];

    if (latest_light_percent < 30) {
        strcpy(color_class, "dark");
        strcpy(latest_status, "DARK");
    } else if (latest_light_percent < 70) {
        strcpy(color_class, "normal");
        strcpy(latest_status, "NORMAL");
    } else {
        strcpy(color_class, "bright");
        strcpy(latest_status, "BRIGHT");
    }

    int content_len = snprintf(page_buffer, BUFFER_SIZE, HTML_TEMPLATE, 
                               color_class, latest_light_percent, latest_status, 
                               latest_light_raw, latest_sample);

    snprintf(cmd, sizeof(cmd), "AT+CIPSEND=%d,%d", active_connection_id, content_len);
    send_command_esp(cmd);
    usleep(50000); 

    uart0_send(page_buffer);
    read_esp_response(500);

    snprintf(cmd, sizeof(cmd), "AT+CIPCLOSE=%d", active_connection_id);
    send_command_esp(cmd);
    active_connection_id = -1;
}


int main()
{
    init_platform();

    int Status;

    //initialize Debug UART (UART1)
    Status = initialize_uart1();
    if (Status != XST_SUCCESS) {
        xil_printf("[ERROR] Debug UART initialization failed\r\n");
        return XST_FAILURE;
    }

    //initialize ESP01 UART (UART0)
    Status = initialize_uart0();
    if(Status != XST_SUCCESS){
        xil_printf("[ERROR] ESP01 UART initialization failed\r\n");
        return XST_FAILURE;
    }

    //initialize SPI
    Status = initialize_spi();
    if(Status != XST_SUCCESS){
        xil_printf("[ERROR] SPI initialization failed\r\n");
        return XST_FAILURE;
    }

    
    //monitor_esp_rx();
    esp_config();
    
    //initialize sensor variables
    u32 sample_count = 0;
    
    while(1){
        //read sensor
        latest_light_raw = read_als();
        latest_light_percent = (u8)((u32)latest_light_raw * 100 / 255);
        sample_count++;

        //check if we received something from the ESP
        if (check_http_request()) {
            xil_printf("[DEBUG] Request received from ID: %d\r\n", active_connection_id);
            send_html_page();
        }
        
        usleep(100000); 
    }   
    
    cleanup_platform();
    return 0;
}