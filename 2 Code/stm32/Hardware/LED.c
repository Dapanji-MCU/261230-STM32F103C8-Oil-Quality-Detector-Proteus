#include "stm32f10x.h"                  // Device header

void LED_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6| GPIO_Pin_7 | GPIO_Pin_8;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	GPIO_SetBits(GPIOA, GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6| GPIO_Pin_7 | GPIO_Pin_8);
}

void BEEP_ON(void)
{
	GPIO_SetBits(GPIOA, GPIO_Pin_4);
}

void BEEP_OFF(void)
{
	GPIO_ResetBits(GPIOA, GPIO_Pin_4);
}

void BEEP_Turn(void)
{
	if (GPIO_ReadOutputDataBit(GPIOA, GPIO_Pin_4) == 0)
	{
		GPIO_ResetBits(GPIOA, GPIO_Pin_4);
	}
	else
	{
		GPIO_SetBits(GPIOA, GPIO_Pin_4);
	}
}



void LED_GREEN_ON(void)
{
	GPIO_ResetBits(GPIOA, GPIO_Pin_5);
}

void LED_GREEN_OFF(void)
{
	GPIO_SetBits(GPIOA, GPIO_Pin_5);
}

void LED_GREEN_Turn(void)
{
	if (GPIO_ReadOutputDataBit(GPIOA, GPIO_Pin_5) == 0)
	{
		GPIO_SetBits(GPIOA, GPIO_Pin_5);
	}
	else
	{
		GPIO_ResetBits(GPIOA, GPIO_Pin_5);
	}
}

void LED_RED_ON(void)
{
	GPIO_ResetBits(GPIOA, GPIO_Pin_6);
}

void LED_RED_OFF(void)
{
	GPIO_SetBits(GPIOA, GPIO_Pin_6);
}

void LED_RED_Turn(void)
{
	if (GPIO_ReadOutputDataBit(GPIOA, GPIO_Pin_6) == 0)
	{
		GPIO_SetBits(GPIOA, GPIO_Pin_6);
	}
	else
	{
		GPIO_ResetBits(GPIOA, GPIO_Pin_6);
	}
}


void LED_YELLOW_ON(void)
{
	GPIO_ResetBits(GPIOA, GPIO_Pin_7);
}

void LED_YELLOW_OFF(void)
{
	GPIO_SetBits(GPIOA, GPIO_Pin_7);
}

void LED_YELLOW_Turn(void)
{
	if (GPIO_ReadOutputDataBit(GPIOA, GPIO_Pin_7) == 0)
	{
		GPIO_SetBits(GPIOA, GPIO_Pin_7);
	}
	else
	{
		GPIO_ResetBits(GPIOA, GPIO_Pin_7);
	}
}


void RELAY_ON(void)
{
	GPIO_SetBits(GPIOA, GPIO_Pin_8);
}

void RELAY_OFF(void)
{
	GPIO_ResetBits(GPIOA, GPIO_Pin_8);
}


