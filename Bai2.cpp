#include "stm32f10x.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_gpio.h"
#include "stm32f10x_exti.h"
#include "stm32f10x_usart.h"
#include "stm32f10x_pwr.h"
#include "stm32f10x_bkp.h"
#include "stm32f10x_rtc.h"
//#include "misc.h"

#define SLEEP_SECONDS 10

/* ==================== delay_ms ==================== */
static void delay_ms(uint32_t ms)
{
    uint32_t i, j;
    for (i = 0; i < ms; i++) {
        for (j = 0; j < 8000; j++) {
            __NOP();
        }
    }
}

/* ==================== UART1 ==================== */
static void UART1_Init(uint32_t baud)
{
    GPIO_InitTypeDef gpio;
    USART_InitTypeDef us;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_AFIO | RCC_APB2Periph_USART1, ENABLE);

    GPIO_StructInit(&gpio);
    gpio.GPIO_Pin = GPIO_Pin_9;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOA, &gpio);

    gpio.GPIO_Pin = GPIO_Pin_10;
    gpio.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &gpio);

    USART_StructInit(&us);
    us.USART_BaudRate = baud;
    us.USART_WordLength = USART_WordLength_8b;
    us.USART_StopBits = USART_StopBits_1;
    us.USART_Parity = USART_Parity_No;
    us.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    us.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    USART_Init(USART1, &us);

    USART_Cmd(USART1, ENABLE);
}

static void UART1_DeInit_PinsLowLeak(void)
{
    GPIO_InitTypeDef gpio;

    USART_Cmd(USART1, DISABLE);
    USART_DeInit(USART1);

    GPIO_StructInit(&gpio);
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    gpio.GPIO_Mode = GPIO_Mode_AIN;

    gpio.GPIO_Pin = GPIO_Pin_9;
    GPIO_Init(GPIOA, &gpio);
    gpio.GPIO_Pin = GPIO_Pin_10;
    GPIO_Init(GPIOA, &gpio);

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, DISABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, DISABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, DISABLE);
}

static void UART1_SendString(const char *s)
{
    while (*s) {
        while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET) {}
        USART_SendData(USART1, (uint16_t)*s++);
    }
    while (USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET) {}
}

/* ==================== RTC & Standby ==================== */
static void RTC_AlarmPending_ClearAll(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
    RTC_ClearFlag(RTC_FLAG_ALR);
    RTC_WaitForLastTask();
    EXTI_ClearITPendingBit(EXTI_Line17);
}

static int RTC_Config_1Hz(void)
{
    uint32_t tout;
    uint32_t prescaler;
    EXTI_InitTypeDef ex;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR | RCC_APB1Periph_BKP, ENABLE);
    PWR_BackupAccessCmd(ENABLE);

    RCC_BackupResetCmd(ENABLE);
    RCC_BackupResetCmd(DISABLE);

    if (BKP_ReadBackupRegister(BKP_DR1) != 0xA5A5) {
        RCC_LSEConfig(RCC_LSE_ON);
        tout = 0x400000;
        while ((RCC_GetFlagStatus(RCC_FLAG_LSERDY) == RESET) && tout--) {}

        if (RCC_GetFlagStatus(RCC_FLAG_LSERDY) == SET) {
            RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);
        } else {
            RCC_LSICmd(ENABLE);
            tout = 0x400000;
            while ((RCC_GetFlagStatus(RCC_FLAG_LSIRDY) == RESET) && tout--) {}
            if (RCC_GetFlagStatus(RCC_FLAG_LSIRDY) == RESET) {
                return 0;
            }
            RCC_RTCCLKConfig(RCC_RTCCLKSource_LSI);
        }

        RCC_RTCCLKCmd(ENABLE);
        RTC_WaitForSynchro();

        if (RCC_GetFlagStatus(RCC_FLAG_LSERDY) == SET)
            prescaler = 32767;
        else
            prescaler = 39999;

        RTC_WaitForLastTask();
        RTC_SetPrescaler(prescaler);
        RTC_WaitForLastTask();

        RTC_SetCounter(0);
        RTC_WaitForLastTask();

        BKP_WriteBackupRegister(BKP_DR1, 0xA5A5);
    } else {
        RCC_RTCCLKCmd(ENABLE);
        RTC_WaitForSynchro();
    }

    RTC_ClearFlag(RTC_FLAG_ALR | RTC_FLAG_OW | RTC_FLAG_SEC);
    RTC_WaitForLastTask();

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
    EXTI_ClearITPendingBit(EXTI_Line17);

    ex.EXTI_Line = EXTI_Line17;
    ex.EXTI_Mode = EXTI_Mode_Event;
    ex.EXTI_Trigger = EXTI_Trigger_Rising;
    ex.EXTI_LineCmd = ENABLE;
    EXTI_Init(&ex);

    RTC_ITConfig(RTC_IT_ALR, ENABLE);
    RTC_WaitForLastTask();

    return 1;
}

static void RTC_SetAlarm_AfterSeconds(uint32_t seconds)
{
    uint32_t now;
    now = RTC_GetCounter();
    RTC_WaitForLastTask();
    RTC_SetAlarm(now + seconds);
    RTC_WaitForLastTask();
}

static void Deinit_Before_Standby(void)
{
    GPIO_InitTypeDef gpio;

    SysTick->CTRL = 0;
    UART1_DeInit_PinsLowLeak();

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    GPIO_StructInit(&gpio);
    gpio.GPIO_Mode = GPIO_Mode_AIN;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    gpio.GPIO_Pin = GPIO_Pin_All;
    GPIO_Init(GPIOB, &gpio);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, DISABLE);
}

static void Enter_Standby_With_RTC(void)
{
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR | RCC_APB1Periph_BKP, ENABLE);
    PWR_BackupAccessCmd(ENABLE);

    PWR_WakeUpPinCmd(DISABLE);

    PWR_ClearFlag(PWR_FLAG_WU);
    PWR_ClearFlag(PWR_FLAG_SB);

    RTC_AlarmPending_ClearAll();

    __SEV();
    __WFE();

    PWR_EnterSTANDBYMode();
}

int main(void)
{
    GPIO_InitTypeDef gpio; /* moved declarations to top for C90 */
    int i;                 /* loop counter reused where needed */
    int k;                 /* another counter if needed */

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);

    /* === C?u hình LED PB12 === */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    GPIO_StructInit(&gpio);
    gpio.GPIO_Pin = GPIO_Pin_12;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOB, &gpio);

    /* === N?u v?a th?c d?y t? Standby, ch?p LED nhanh === */
    if (PWR_GetFlagStatus(PWR_FLAG_SB) != RESET) {
        PWR_ClearFlag(PWR_FLAG_SB);
        for (i = 0; i < 3; i++) {
            GPIO_SetBits(GPIOB, GPIO_Pin_12);
            delay_ms(100);
            GPIO_ResetBits(GPIOB, GPIO_Pin_12);
            delay_ms(100);
        }
    }

    PWR_ClearFlag(PWR_FLAG_WU);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
    EXTI_ClearITPendingBit(EXTI_Line17);

    UART1_Init(115200);
    UART1_SendString("Standby 10s, chi giu RTC...\r\n");

    /* === Nháy LED tr??c khi ng? === */
    for (i = 0; i < 5; i++) {
        GPIO_SetBits(GPIOB, GPIO_Pin_12);
        delay_ms(200);
        GPIO_ResetBits(GPIOB, GPIO_Pin_12);
        delay_ms(200);
    }

    if (!RTC_Config_1Hz()) {
        UART1_SendString("Khong khoi tao duoc RTC!\r\n");
        while (1) {
            delay_ms(500);
        }
    }

    RTC_AlarmPending_ClearAll();
    RTC_SetAlarm_AfterSeconds(SLEEP_SECONDS);

    UART1_SendString("Da dat RTC Alarm sau 10s. Tien hanh vao Standby...\r\n");

    Deinit_Before_Standby();
    delay_ms(50);
    Enter_Standby_With_RTC();

    while (1) {}
}

