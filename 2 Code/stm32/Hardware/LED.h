#ifndef __LED_H
#define __LED_H

// GPIO初始化函数（初始化蜂鸣器、LED、继电器对应的GPIO口）
void LED_Init(void);

// 蜂鸣器控制函数
void BEEP_ON(void);         // 蜂鸣器开启
void BEEP_OFF(void);        // 蜂鸣器关闭
void BEEP_Turn(void);       // 蜂鸣器状态翻转

// 绿色LED控制函数
void LED_GREEN_ON(void);    // 绿色LED开启
void LED_GREEN_OFF(void);   // 绿色LED关闭
void LED_GREEN_Turn(void);  // 绿色LED状态翻转

// 红色LED控制函数
void LED_RED_ON(void);      // 红色LED开启
void LED_RED_OFF(void);     // 红色LED关闭
void LED_RED_Turn(void);    // 红色LED状态翻转

// 黄色LED控制函数
void LED_YELLOW_ON(void);   // 黄色LED开启
void LED_YELLOW_OFF(void);  // 黄色LED关闭
void LED_YELLOW_Turn(void); // 黄色LED状态翻转

// 继电器控制函数
void RELAY_ON(void);        // 继电器吸合
void RELAY_OFF(void);       // 继电器释放
#endif
