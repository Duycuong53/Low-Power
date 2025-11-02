#include "stm32f10x.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_gpio.h"
#include "stm32f10x_usart.h"
#include "stm32f10x_pwr.h"
#include "stm32f10x_bkp.h"
#include "stm32f10x_rtc.h"
#include "misc.h"

#define SLEEP_SECONDS 10  // s? giây ng?

void UART1_Init(void);
void UART1_SendString(const char *s);
void RTC_Config(void);
void Enter_Standby(void);
void DelaySimple(void);

int main(void)
{
    SystemInit();
    UART1_Init();

    if (PWR_GetFlagStatus(PWR_FLAG_SB) == RESET)
    {
        UART1_SendString("==== BAT DAU CHU KY MOI ====\r\n");
    }
    else
    {
        PWR_ClearFlag(PWR_FLAG_SB);
        UART1_SendString(">>> Thuc day tu Standby <<<\r\n");
    }

    RTC_Config();

    UART1_SendString("Gui du lieu UART truoc khi ngu...\r\n");
    while (USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET);

    UART1_SendString("Vao Standby sau 3 giay...\r\n");
    DelaySimple();  // delay th? công

    Enter_Standby();

    while (1);
}

/* ========== Delay don gi?n (thay for inline ki?u C89) ========== */
void DelaySimple(void)
{
    volatile uint32_t i;
    for (i = 0; i < 3000000; i++);
}

/* ========== UART ========== */
void UART1_Init(void)
{
    GPIO_InitTypeDef gpio;
    USART_InitTypeDef us;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1 | RCC_APB2Periph_GPIOA, ENABLE);

    // PA9 (TX)
    gpio.GPIO_Pin = GPIO_Pin_9;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOA, &gpio);

    // PA10 (RX)
    gpio.GPIO_Pin = GPIO_Pin_10;
    gpio.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &gpio);

    us.USART_BaudRate = 115200;
    us.USART_WordLength = USART_WordLength_8b;
    us.USART_StopBits = USART_StopBits_1;
    us.USART_Parity = USART_Parity_No;
    us.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    us.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    USART_Init(USART1, &us);
    USART_Cmd(USART1, ENABLE);
}

void UART1_SendString(const char *s)
{
    while (*s)
    {
        USART_SendData(USART1, *s++);
        while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
    }
}

/* ========== RTC c?u hình báo th?c ========== */
void RTC_Config(void)
{
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR | RCC_APB1Periph_BKP, ENABLE);
    PWR_BackupAccessCmd(ENABLE);

    RCC_LSEConfig(RCC_LSE_ON);
    while (RCC_GetFlagStatus(RCC_FLAG_LSERDY) == RESET);

    RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);
    RCC_RTCCLKCmd(ENABLE);
    RTC_WaitForSynchro();

    RTC_SetPrescaler(32767); // 1Hz
    RTC_WaitForLastTask();

    RTC_SetCounter(0);
    RTC_WaitForLastTask();
    RTC_SetAlarm(SLEEP_SECONDS);
    RTC_WaitForLastTask();

    RTC_ITConfig(RTC_IT_ALR, ENABLE);
    RTC_WaitForLastTask();
}

/* ========== Standby mode ========== */
void Enter_Standby(void)
{
    PWR_ClearFlag(PWR_FLAG_WU);
    PWR_EnterSTANDBYMode();
}

