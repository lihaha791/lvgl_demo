/*
* Copyright 2025 NXP
* NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
* accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
* activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
* comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
* terms, then you may not retain, install, activate or otherwise use the software.
*/


#include "../printer.h"

#if LV_USE_DEMO_Printer


void scrHome_clock_1_timer(lv_timer_t *timer)
{
    lv_ui *ui = timer->user_data;
    clock_count_12(&ui->scrHome_clock_1.hour_value,
                    &ui->scrHome_clock_1.min_value,
                    &ui->scrHome_clock_1.sec_value,
                    ui->scrHome_clock_1.meridiem);
    sprintf(ui->scrHome_clock_1.showbuf,
                "%d:%02d:%02d %s",
                ui->scrHome_clock_1.hour_value,
                ui->scrHome_clock_1.min_value,
                ui->scrHome_clock_1.sec_value,
                ui->scrHome_clock_1.meridiem);
    if(lv_obj_is_valid(ui->scrHome_clock_1.clock))
    {
        lv_dclock_set_text(ui->scrHome_clock_1.clock, ui->scrHome_clock_1.showbuf);
        // LV_LOG_USER("Time: %s", ui->scrHome_clock_1.showbuf);
    }
}

/**
 * @brief 打开指定的串口并进行基本参数配置，Windows环境下的串口设备通信开发
 * 
 * @param portName  串口号
 * @param baudRate  波特率
 * @return HANDLE  串口句柄供后续读写操作使用
 */
/*
HANDLE OpenSerialPort(const char* portName, int baudRate)
{
    HANDLE hSerial = CreateFileA(portName, //打开串口
                                    GENERIC_READ | GENERIC_WRITE, 
                                    0, 
                                    NULL, 
                                    OPEN_EXISTING, 
                                    FILE_ATTRIBUTE_NORMAL, 
                                    NULL);
    if (hSerial == INVALID_HANDLE_VALUE)
    {
        return INVALID_HANDLE_VALUE;//错误
    }
    DCB dcbSerialParams = {0};
    dcbSerialParams.DCBlength = sizeof(dcbSerialParams);
    if (!GetCommState(hSerial, &dcbSerialParams)) //获取当前串口配置
    {
        CloseHandle(hSerial); //关闭内核对象句柄的函数调用
        return INVALID_HANDLE_VALUE;
    }
    dcbSerialParams.BaudRate = baudRate;//设置参数
    dcbSerialParams.ByteSize = 8;
    dcbSerialParams.Parity = NOPARITY;
    dcbSerialParams.StopBits = ONESTOPBIT;
    dcbSerialParams.fDtrControl = DTR_CONTROL_DISABLE;
    dcbSerialParams.fRtsControl = RTS_CONTROL_DISABLE;
    if (!SetCommState(hSerial, &dcbSerialParams)) //应用参数
    {
        CloseHandle(hSerial);
        return INVALID_HANDLE_VALUE;
    }
    COMMTIMEOUTS timeouts = {0};
    timeouts.ReadIntervalTimeout = 50;//设置超时参数
    timeouts.ReadTotalTimeoutConstant = 50;
    timeouts.ReadTotalTimeoutMultiplier = 10;
    timeouts.WriteTotalTimeoutConstant = 50;
    timeouts.WriteTotalTimeoutMultiplier = 10;
    if (!SetCommTimeouts(hSerial, &timeouts)) //应用参数
    {
        CloseHandle(hSerial);
        return INVALID_HANDLE_VALUE;
    }
    return hSerial;
}


void NiMingSendData(lv_ui *ui,unsigned char ADDR,unsigned int A,unsigned int B)
{
    // DWORD bytesWritten;
    uint8_t sumcheck,addcheck,len;
    unsigned char Data[12];
    Data[0]=0xAB;//帧头
    Data[1]=0x00;//源地址
    Data[2]=0x00;//目标地址
    Data[3]=ADDR;//功能码 0xF1~0xFA
    Data[4]=0x04;//数据长度
    Data[5]=0x00;//数据长度
    Data[6]=A;
    Data[7]=A>>8;
    Data[8]=B;
    Data[9]=B>>8;

    len = Data[4]+ Data[5] * 256;
    for(int i=0;i<len+6;i++) 
    {
        sumcheck += Data[i];
        addcheck += sumcheck;
    }
    Data[10]=sumcheck;//校验
    Data[11]=addcheck;//校验
    // if(!WriteFile(ui->SendData.hSerial, Data, 11, &bytesWritten, NULL))
    //     printf("err: %d\n", GetLastError());
    // else
    //     printf("bytesWritten  %d\n", bytesWritten);
    // UART_SendData(Data,11);
    DWORD bytesWritten;
    static bool hhhhhhhhhh =false; 
    if(hhhhhhhhhh==false){
        guider_ui.SendData.hSerial = OpenSerialPort("COM1", 115200);
        if(guider_ui.SendData.hSerial != INVALID_HANDLE_VALUE) 
        {
            printf("COM1 ok\n");
        }
        hhhhhhhhhh =true;
    }

    if(!WriteFile(guider_ui.SendData.hSerial, Data, 12, &bytesWritten, NULL))
        printf("err: %d\n", GetLastError());
    // else
        // printf("bytesWritten  %d\n", bytesWritten);





}

void NiMingSendData_timer(lv_timer_t *timer)
{
    lv_ui *ui = timer -> user_data;
    ui->SendData.ADDR = 0xF1;
    ui->SendData.A = ui->scrHome_clock_1.min_value;
    ui->SendData.B = ui->scrHome_clock_1.sec_value;
    NiMingSendData(ui ,ui->SendData.ADDR, ui->SendData.A, ui->SendData.B);
}
*/


#endif