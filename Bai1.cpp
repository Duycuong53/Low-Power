#include "stm32f10x.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_gpio.h"
#include "stm32f10x_exti.h"
#include "misc.h"   // cho NVIC

#ifndef USE_WFI
#define USE_WFI 1   // =1 dùng WFI; =0 dùng WFE
#endif

static void Wakeup_PA0_EXTI_Falling_Init(void);
static void delay_ms(uint32_t ms);

static void delay_ms(uint32_t ms)
{
	uint32_t i, j;
	for (i = 0; i < ms; i++) {
		for (j = 0; j < 8000; j++) {
			__NOP();
		}
	}
}

int main(void)
{
	GPIO_InitTypeDef gpio;
	int k;

	// 1) B?t clock cho GPIOB
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

	// 2) C?u hình PB12 là Output Push-Pull
	GPIO_StructInit(&gpio);
	gpio.GPIO_Pin   = GPIO_Pin_12;
	gpio.GPIO_Speed = GPIO_Speed_2MHz;
	gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
	GPIO_Init(GPIOB, &gpio);

	// 3) Nháy LED vài l?n
	for (k = 0; k < 5; k++) {
		GPIO_SetBits(GPIOB, GPIO_Pin_12);
		delay_ms(300);
		GPIO_ResetBits(GPIOB, GPIO_Pin_12);
		delay_ms(300);
	}

	// 4) T?t LED, gi?i phóng GPIO
	GPIO_ResetBits(GPIOB, GPIO_Pin_12);
	GPIO_DeInit(GPIOB);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, DISABLE);

	// 5) C?u hình ng?t PA0
	Wakeup_PA0_EXTI_Falling_Init();

	// 6) ??m b?o không ? Deep Sleep
	SCB->SCR &= ~SCB_SCR_SLEEPDEEP_Msk;

#if USE_WFI
	__WFI();
#else
	SCB->SCR |= SCB_SCR_SEVONPEND_Msk;
	__SEV();
	__WFE();
	__WFE();
#endif

	// === Sau khi nh?n nút, CPU t?nh d?y ===
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
	GPIO_StructInit(&gpio);
	gpio.GPIO_Pin   = GPIO_Pin_12;
	gpio.GPIO_Speed = GPIO_Speed_2MHz;
	gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
	GPIO_Init(GPIOB, &gpio);

	GPIO_SetBits(GPIOB, GPIO_Pin_12);
	delay_ms(1000);
	GPIO_ResetBits(GPIOB, GPIO_Pin_12);

	while (1) {
		__NOP();
	}
}

// ====================
// Hàm c?u hình PA0 làm ngu?n ?ánh th?c
// ====================
static void Wakeup_PA0_EXTI_Falling_Init(void)
{
	GPIO_InitTypeDef gpio;
	EXTI_InitTypeDef exti;
	NVIC_InitTypeDef nvic;

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_AFIO, ENABLE);

	// PA0 input có pull-up
	GPIO_StructInit(&gpio);
	gpio.GPIO_Pin  = GPIO_Pin_0;
	gpio.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_Init(GPIOA, &gpio);

	GPIO_EXTILineConfig(GPIO_PortSourceGPIOA, GPIO_PinSource0);

	EXTI_StructInit(&exti);
	exti.EXTI_Line = EXTI_Line0;
	exti.EXTI_Mode = EXTI_Mode_Interrupt;
	exti.EXTI_Trigger = EXTI_Trigger_Falling;
	exti.EXTI_LineCmd = ENABLE;
	EXTI_Init(&exti);

	EXTI_ClearITPendingBit(EXTI_Line0);

	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	nvic.NVIC_IRQChannel = EXTI0_IRQn;
	nvic.NVIC_IRQChannelPreemptionPriority = 2;
	nvic.NVIC_IRQChannelSubPriority = 0;
	nvic.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&nvic);
}

// ====================
// Trình ph?c v? ng?t PA0
// ====================
void EXTI0_IRQHandler(void)
{
	if (EXTI_GetITStatus(EXTI_Line0) != RESET) {
		EXTI_ClearITPendingBit(EXTI_Line0);
		// Khi nh?n nút, MCU th?c d?y ? ?ây
	}
}

