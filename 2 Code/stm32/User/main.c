/*******************************************************************************
 * 基于 STM32F103C8 的食用油品质检测仪（Proteus 8.17 仿真，OSC=72MHZ）
 *
 * 主控：STM32F103C8（Cortex-M3，72 MHz），Keil.STM32F1xx_DFP.2.3.0
 * 采集：DS18B20 温度（PB0）、MQ-135 气体百分比（ADC1 CH0）、RGB 三通道（ADC1 CH1~CH3）
 * 判定：MQ135>=60 或 R>=180 为变质（红灯+蜂鸣器）；MQ135>=30 为劣化（黄灯）；
 *       其余为合格（绿灯）。默认阈值 30 / 60 / 180，可在设置页调整。
 * 交互：K1 在数据页启动检测（继电器搅拌 3 s、静置 3 s）或在设置页切换设置项，
 *       K2 切页，K3/K4 增减阈值；OLED 三页为实时数据、阈值设置、检测结果，
 *       TIM2 每 10 ms 中断、500 ms 刷新数据页。
 * 编译：Keil uVision V5.37.0.0 / MDK-ARM Plus 5.37.0.0，Armcc V5.06 update 7（AC5），
 *       STM32F10x 标准外设库，输出 Objects/Project.hex
 * 许可：源码 MIT；文档与仿真/硬件工程禁止转售，详见 LICENSE.md
 *******************************************************************************/
#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "AD.h"
#include "LED.h"
#include "ds18b20.h"   
#include <stdio.h>     
#include "key.h"

// --- 传感器与数据变量 ---
uint16_t ADValue;
short temperature;    	   
uint8_t MQ135_Percent;  
uint8_t R_Value, G_Value, B_Value;

// --- 阈值与状态变量 ---
uint8_t Thresh_MQ_Warn = 30;  // 劣化警告阈值 (黄灯)
uint8_t Thresh_MQ_Bad  = 60;  // 变质报警阈值 (红灯+蜂鸣器)
uint8_t Thresh_R_Bad   = 180; // 颜色变深阈值

uint8_t Oil_Quality = 0;      // 品质结果：0-合格, 1-劣化, 2-变质
uint8_t Setting_Index = 0;    // 设置界面的光标 (0或1)

// --- 页面枚举 ---
typedef enum {
    PAGE_DATA = 0,    // 实时数据页面
    PAGE_SETTING,     // 阈值设置页面
    PAGE_RESULT       // 检测结果页面
} PageMode;

PageMode Current_Page = PAGE_DATA;

// --- 定时器轮询标志位 ---
uint16_t Count_10ms = 0;
uint8_t Flag_500ms_Update = 0;  // 500ms 刷新标志位

// --- 函数声明 ---
void Timer_Init(void);
void System_Init(void);
void Update_Sensor_Data(void);
void Start_Detection(void);
void Display_Page(void);

int main(void)
{
	uint8_t KeyNum = 0;
	
    System_Init(); // 硬件初始化集合
	
    // 初始清屏
    OLED_Clear();
	
	while (1)
	{
        // 1. 获取按键键码 (非阻塞式读取最佳)
        KeyNum = Key_GetNum(); 
		
        // ================== 按键逻辑处理 ==================
        if (KeyNum == 2) // K2: 切换页面
        {
			if(Current_Page == PAGE_RESULT)
			{
				BEEP_OFF();
			}
            Current_Page++;
            if (Current_Page > PAGE_SETTING) Current_Page = PAGE_DATA;
			
            OLED_Clear(); // 切换页面时清屏
            Display_Page(); // 立即刷新一次UI
        }
        
        if (Current_Page == PAGE_DATA) // --- 实时数据页 ---
        {
            if (KeyNum == 1) // K1: 开始检测流程
            {
                Start_Detection();
            }
        }
        else if (Current_Page == PAGE_SETTING) // --- 阈值设置页 ---
        {
            if (KeyNum == 1) // K1: 切换设置项
            {
                // 光标在 0、1、2 之间循环切换
                Setting_Index++;
                if (Setting_Index > 2) 
                {
                    Setting_Index = 0; 
                }
                Display_Page();
            }
            if (KeyNum == 3) // K3: 增加阈值
            {
                if(Setting_Index == 0 && Thresh_MQ_Warn < 100) Thresh_MQ_Warn++;
                else if(Setting_Index == 1 && Thresh_MQ_Bad < 100)  Thresh_MQ_Bad++;
                else if(Setting_Index == 2 && Thresh_R_Bad < 255)   Thresh_R_Bad++; // R值上限为255
                Display_Page();
            }
            if (KeyNum == 4) // K4: 减小阈值
            {
                if(Setting_Index == 0 && Thresh_MQ_Warn > 0) Thresh_MQ_Warn--;
                else if(Setting_Index == 1 && Thresh_MQ_Bad > 0)  Thresh_MQ_Bad--;
                else if(Setting_Index == 2 && Thresh_R_Bad > 0)   Thresh_R_Bad--;   // R值下限为0
                Display_Page();
            }
        }

        // ================== 定时器轮询任务 (每500ms执行一次) ==================
        if (Flag_500ms_Update == 1)
        {
            Flag_500ms_Update = 0; // 清除标志位
            
            // 只有在数据页面时，才持续采集并刷新屏幕
            if (Current_Page == PAGE_DATA)
            {
                Update_Sensor_Data();
                Display_Page();
            }
        }
	}
}

// ---------------------------------------------------------
// 定时器2中断服务函数
// ---------------------------------------------------------
void TIM2_IRQHandler(void)
{
	if (TIM_GetITStatus(TIM2, TIM_IT_Update) == SET)
	{
		Count_10ms ++;
        if (Count_10ms >= 50)  // 50 * 10ms = 500ms
        {
            Count_10ms = 0;
            Flag_500ms_Update = 1; // 告诉主循环：500ms到了，该刷新了
        }
		TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
	}
}

// ---------------------------------------------------------
// 系统硬件初始化
// ---------------------------------------------------------
void System_Init(void)
{
    LED_Init();
	LED_GREEN_OFF(); LED_RED_OFF(); LED_YELLOW_OFF();
    BEEP_OFF(); RELAY_OFF();
	
	OLED_Init();
	Key_Init();
	AD_Init();
	Timer_Init();
    
	while(DS18B20_Init())	// DS18B20初始化检测
	{
		OLED_ShowString(1, 1, "DS18B20 Error!");
        Delay_ms(500);
	}
    
}

// ---------------------------------------------------------
// 传感器数据采集
// ---------------------------------------------------------
void Update_Sensor_Data(void)
{
    temperature = DS18B20_Get_Temp();	
    MQ135_Percent = (uint8_t)(((float)AD_GetValue(ADC_Channel_0) / 4094.0f) * 100.0f);
    R_Value = (uint8_t)(((float)AD_GetValue(ADC_Channel_1) / 4094.0f) * 255.0f);
    G_Value = (uint8_t)(((float)AD_GetValue(ADC_Channel_2) / 4094.0f) * 255.0f);
    B_Value = (uint8_t)(((float)AD_GetValue(ADC_Channel_3) / 4094.0f) * 255.0f);
}

// ---------------------------------------------------------
// 开始检测流程 (搅拌 -> 静置 -> 检测 -> 报警判定)
// ---------------------------------------------------------
void Start_Detection(void)
{
    OLED_Clear();
    
    // 1. 继电器吸合，启动搅拌
    OLED_ShowString(2, 2, "Motor Stirring");
    RELAY_ON();       
    Delay_ms(3000);   // 搅拌3秒
    RELAY_OFF();      
    
    // 2. 继电器断开，静置释放气体
    OLED_Clear();
    OLED_ShowString(2, 2, "Oil Settling..");
    Delay_ms(3000);   // 静置3秒
    
    // 3. 采集最新数据进行判定
    Update_Sensor_Data();
    
    // 4. 品质判定核心算法
    if (MQ135_Percent >= Thresh_MQ_Bad || R_Value >= Thresh_R_Bad) {
        Oil_Quality = 2; // 变质
    } else if (MQ135_Percent >= Thresh_MQ_Warn) {
        Oil_Quality = 1; // 劣化
    } else {
        Oil_Quality = 0; // 合格
    }
    
    // 5. 更新声光报警设备
    LED_GREEN_OFF(); LED_YELLOW_OFF(); LED_RED_OFF(); BEEP_OFF();
    
    if (Oil_Quality == 0) {
        LED_GREEN_ON();
    } else if (Oil_Quality == 1) {
        LED_YELLOW_ON();
    } else if (Oil_Quality == 2) {
        LED_RED_ON();
        BEEP_ON();  // 超过变质阈值，蜂鸣器报警
    }
    
    // 6. 自动跳转到结果页面并展示
    Current_Page = PAGE_RESULT;
    OLED_Clear();
    Display_Page();
}

// ---------------------------------------------------------
// OLED 页面渲染逻辑
// ---------------------------------------------------------
void Display_Page(void)
{
    if (Current_Page == PAGE_DATA)
    {
        OLED_ShowString(1, 1, "Temp:     C");
        OLED_ShowNum(1, 7, temperature/10, 3);
        
        OLED_ShowString(2, 1, "MQ-135:    %");
        OLED_ShowNum(2, 9, MQ135_Percent, 3);
        
        OLED_ShowString(3, 1, "RGB:"); 
        OLED_ShowNum(4, 1, R_Value, 3);  
        OLED_ShowNum(4, 7, G_Value, 3);  
        OLED_ShowNum(4, 13, B_Value, 3); 
    }
    else if (Current_Page == PAGE_SETTING)
    {
        OLED_ShowString(1, 1, "- SETTING -");
        
        OLED_ShowString(2, 1, "Warn Val:");
        OLED_ShowNum(2, 11, Thresh_MQ_Warn, 3);
        
        OLED_ShowString(3, 1, "Bad  Val:");
        OLED_ShowNum(3, 11, Thresh_MQ_Bad, 3);
		
        OLED_ShowString(4, 1, "ColorVal:");
        OLED_ShowNum(4, 11, Thresh_R_Bad, 3);
        
		
        // 显示光标指示当前修改项
        if(Setting_Index == 0) {
            OLED_ShowString(2, 15, "<-");
            OLED_ShowString(3, 15, "  ");
			OLED_ShowString(4, 15, "  ");
        } else if(Setting_Index == 1) {
            OLED_ShowString(2, 15, "  ");
            OLED_ShowString(3, 15, "<-");
			OLED_ShowString(4, 15, "  ");
        } else if(Setting_Index == 2) {
            OLED_ShowString(2, 15, "  ");
			OLED_ShowString(3, 15, "  ");
            OLED_ShowString(4, 15, "<-");
        }
    }
    else if (Current_Page == PAGE_RESULT)
    {
        OLED_ShowString(1, 1, "- RESULT -");
        
        OLED_ShowString(2, 1, "Gas Lv: ");
        OLED_ShowNum(2, 9, MQ135_Percent, 3);
        
        OLED_ShowString(3, 1, "Status:");
        if (Oil_Quality == 0) {
            OLED_ShowString(3, 9, "GOOD    "); // 合格
        } else if (Oil_Quality == 1) {
            OLED_ShowString(3, 9, "WARNING "); // 劣化
        } else if (Oil_Quality == 2) {
            OLED_ShowString(3, 9, "SPOILED "); // 变质
        }
        
        OLED_ShowString(4, 1, "Press K2 Exit ");
    }
}

// ---------------------------------------------------------
// 定时器初始化 (修改为了10ms中断)
// ---------------------------------------------------------
void Timer_Init(void)
{
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
	
	TIM_InternalClockConfig(TIM2);
	
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
    
    // 修改为 10ms 中断一次 (72MHz / 7200 / 100 = 100Hz = 10ms)
	TIM_TimeBaseInitStructure.TIM_Period = 100 - 1;       
	TIM_TimeBaseInitStructure.TIM_Prescaler = 7200 - 1;   
    
	TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;
	TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);
	
	TIM_ClearFlag(TIM2, TIM_FLAG_Update);
	TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);
	
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	
	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
	NVIC_Init(&NVIC_InitStructure);
	
	TIM_Cmd(TIM2, ENABLE);
}



