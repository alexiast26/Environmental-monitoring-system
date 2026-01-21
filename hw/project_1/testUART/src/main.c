/******************************************************************************
* Copyright (C) 2023 Advanced Micro Devices, Inc. All Rights Reserved.
* SPDX-License-Identifier: MIT
******************************************************************************/
/*
 * helloworld.c: simple test application
 *
 * This application configures UART 16550 to baud rate 9600.
 * PS7 UART (Zynq) is not initialized by this application, since
 * bootrom/bsp configures it to baud rate 115200
 *
 * ------------------------------------------------
 * | UART TYPE   BAUD RATE                        |
 * ------------------------------------------------
 *   uartns550   9600
 *   uartlite    Configurable only in HW design
 *   ps7_uart    115200 (configured by bootrom/bsp)
 */

#include <stdio.h>
#include <xuartps_hw.h>
#include "platform.h"
#include "xil_printf.h"
#include "xuartps.h"
#include "xparameters.h"

#ifndef SDT
#define UART_DEVICE_ID                      XPAR_XUARTPS_0_DEVICE_ID
#define DEBUG_UART_DEVICE_ID                XPAR_XUARTPS_1_DEVICE_ID
#else
#define	XUARTPS_BASEADDRESS	                XPAR_XUARTPS_0_BASEADDR
#define	DEBUG_XUARTPS_BASEADDRESS	        XPAR_XUARTPS_1_BASEADDR
#endif



XUartPs Uart_PS;
XUartPs Debug_Uart_PS;

int main()
{
    init_platform();

    int Status;
    XUartPs_Config *Config;

#ifndef SDT
	Config = XUartPs_LookupConfig(DEBUG_UART_DEVICE_ID);
#else
	Config = XUartPs_LookupConfig(DEBUG_XUARTPS_BASEADDRESS);
#endif
	if (NULL == Config) {
		return XST_FAILURE;
	}

	Status = XUartPs_CfgInitialize(&Debug_Uart_PS, Config, Config->BaseAddress);
	if (Status != XST_SUCCESS) {
		return XST_FAILURE;
	}

    XUartPs_SetBaudRate(&Debug_Uart_PS, 115200);

    XUartPs_SetOperMode(&Debug_Uart_PS, XUARTPS_OPER_MODE_NORMAL);

    Status = XUartPs_SelfTest(&Debug_Uart_PS);
    if (Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

#ifndef SDT
	Config = XUartPs_LookupConfig(UART_DEVICE_ID);
#else
	Config = XUartPs_LookupConfig(XUARTPS_BASEADDRESS);
#endif
	if (NULL == Config) {
		return XST_FAILURE;
	}

	Status = XUartPs_CfgInitialize(&Uart_PS, Config, Config->BaseAddress);
	if (Status != XST_SUCCESS) {
		return XST_FAILURE;
	}

    XUartPs_SetBaudRate(&Uart_PS, 115200);

    XUartPs_SetOperMode(&Uart_PS, XUARTPS_OPER_MODE_NORMAL);

    Status = XUartPs_SelfTest(&Uart_PS);
    if (Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    print("Hello World\r\n");
    xil_printf("Send via xil_printf\r\n");
    u8 hello[] = "Send via XUartPS_Send\r\n";
    for (int i = 0; i < strlen(hello); i++)
    {
        while (XUartPs_IsTransmitFull(Debug_Uart_PS.Config.BaseAddress));
        // XUartPs_Send(&Debug_Uart_PS, hello + i, 1);
        XUartPs_SendByte(Debug_Uart_PS.Config.BaseAddress, hello[i]);
    }
    
    
    int d = 0;
    u8 receiveBuffer[33] = { 0 };
    while (1)
    {
        xil_printf("Wait a decimal value, write -1 to stop\r\n");

        u8 recvByte = 0;
        int receivedBytesCount = 0;
        while (recvByte != '\n' && receivedBytesCount < 32)
        {
            if (XUartPs_Recv(&Debug_Uart_PS, &recvByte, 1))
            {
                receiveBuffer[receivedBytesCount++] = recvByte;
            }
        }
        receiveBuffer[receivedBytesCount] = '\0';

        sscanf((const char*)receiveBuffer, "%d", &d);
        if (d == -1)
            break;

        xil_printf("Decimal Value = %d\r\n", d);

        sleep(1);
    }

    xil_printf("Demo end\r\n");

    cleanup_platform();
    return 0;
}
