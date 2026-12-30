#ifndef __DS18B20_H
#define __DS18B20_H 
#include "sys.h"   
//////////////////////////////////////////////////////////////////////////////////	 
//ALIENTEK战舰STM32开发板
//DS18B20驱动代码	   
//修改：将PG11改为PB0
//////////////////////////////////////////////////////////////////////////////////

//IO方向设置（PB0属于GPIOx_CRL寄存器，对应引脚0-7，配置位0-3）
#define DS18B20_IO_IN()  {GPIOB->CRL&=0XFFFFFFF0;GPIOB->CRL|=8<<0;}  //PB0输入模式
#define DS18B20_IO_OUT() {GPIOB->CRL&=0XFFFFFFF0;GPIOB->CRL|=3<<0;}  //PB0输出模式
////IO操作函数											   
#define	DS18B20_DQ_OUT PBout(0) //数据端口	PB0 
#define	DS18B20_DQ_IN  PBin(0)  //数据端口	PB0 
   	
u8 DS18B20_Init(void);//初始化DS18B20
short DS18B20_Get_Temp(void);//获取温度
void DS18B20_Start(void);//开始温度转换
void DS18B20_Write_Byte(u8 dat);//写入一个字节
u8 DS18B20_Read_Byte(void);//读出一个字节
u8 DS18B20_Read_Bit(void);//读出一个位
u8 DS18B20_Check(void);//检测是否存在DS18B20
void DS18B20_Rst(void);//复位DS18B20    


#endif




