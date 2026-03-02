#include "gd32l23x.h"
#include "oled.h"
#include "systick.h"
#include "oled_font.h"

uint8_t OLED_GRAM[144][8];

void OLED_IO_Init(void)
{
	rcu_periph_clock_enable(OLED_RCU); //使能OLED所在RCC时钟
	
	gpio_mode_set(OLED_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_PULLUP, OLED_SCL_PIN | OLED_SDA_PIN | OLED_RES_PIN | OLED_DC_PIN | OLED_CS_PIN); //将OLED所有IO引脚配置为输出模式，设置上拉
	gpio_output_options_set(OLED_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, OLED_SCL_PIN | OLED_SDA_PIN | OLED_RES_PIN | OLED_DC_PIN | OLED_CS_PIN); // 将OLED所有IO引脚配置为推挽模式，最高支持50MHz
	
	gpio_bit_set(OLED_PORT, OLED_SCL_PIN | OLED_SDA_PIN | OLED_RES_PIN | OLED_DC_PIN | OLED_CS_PIN); // 初始化后先将所有IO拉高
}

void OLED_Init(void)
{
	OLED_IO_Init();
	
	// OLED上电后需要一个低电平复位信号
	CLR_OLED_RES;
	delay_1ms(200);
	SET_OLED_RES;
	
	OLED_Write_Byte(0xAE, OLED_CMD); //--turn off oled panel
	OLED_Write_Byte(0x00, OLED_CMD); //---set low column address
	OLED_Write_Byte(0x10, OLED_CMD); //---set high column address
	OLED_Write_Byte(0x40, OLED_CMD); //--set start line address  Set Mapping RAM Display Start Line (0x00~0x3F)
	OLED_Write_Byte(0x81, OLED_CMD); //--set contrast control register
	OLED_Write_Byte(0xCF, OLED_CMD); // Set SEG Output Current Brightness
	OLED_Write_Byte(0xA1, OLED_CMD); //--Set SEG/Column Mapping     0xa0左右反置 0xa1正常
	OLED_Write_Byte(0xC8, OLED_CMD); //Set COM/Row Scan Direction   0xc0上下反置 0xc8正常
	OLED_Write_Byte(0xA6, OLED_CMD); //--set normal display
	OLED_Write_Byte(0xA8, OLED_CMD); //--set multiplex ratio(1 to 64)
	OLED_Write_Byte(0x3f, OLED_CMD); //--1/64 duty
	OLED_Write_Byte(0xD3, OLED_CMD); //-set display offset	Shift Mapping RAM Counter (0x00~0x3F)
	OLED_Write_Byte(0x00, OLED_CMD); //-not offset
	OLED_Write_Byte(0xd5, OLED_CMD); //--set display clock divide ratio/oscillator frequency
	OLED_Write_Byte(0x80, OLED_CMD); //--set divide ratio, Set Clock as 100 Frames/Sec
	OLED_Write_Byte(0xD9, OLED_CMD); //--set pre-charge period
	OLED_Write_Byte(0xF1, OLED_CMD); //Set Pre-Charge as 15 Clocks & Discharge as 1 Clock
	OLED_Write_Byte(0xDA, OLED_CMD); //--set com pins hardware configuration
	OLED_Write_Byte(0x12, OLED_CMD);
	OLED_Write_Byte(0xDB, OLED_CMD); //--set vcomh
	OLED_Write_Byte(0x40, OLED_CMD); //Set VCOM Deselect Level
	OLED_Write_Byte(0x20, OLED_CMD); //-Set Page Addressing Mode (0x00/0x01/0x02)
	OLED_Write_Byte(0x02, OLED_CMD); //
	OLED_Write_Byte(0x8D, OLED_CMD); //--set Charge Pump enable/disable
	OLED_Write_Byte(0x14, OLED_CMD); //--set(0x10) disable
	OLED_Write_Byte(0xA4, OLED_CMD); // Disable Entire Display On (0xa4/0xa5)
	OLED_Write_Byte(0xA6, OLED_CMD); // Disable Inverse Display On (0xa6/a7) 
	OLED_Clear();
	OLED_Write_Byte(0xAF, OLED_CMD);
}

void OLED_Write_Byte(uint8_t data,uint8_t cmd)
{	
	uint8_t i;
	
	if ( cmd ) // 需要进行写数据操作
	{
		SET_OLED_DC; //DC为高电平时，写数据
	}
	else // 需要进行写命令操作
	{
		CLR_OLED_DC; //DC为低电平时，写命令
	}

	CLR_OLED_CS; //拉低CS引脚，使能OLED准备写操作
	
	for (i = 0; i < 8; i++) // SCL和SDA配合时序逐位写
	{
		CLR_OLED_SCL;
		
		if ( data & 0x80 )
		{
			SET_OLED_SDA;
		}
		else
		{
			CLR_OLED_SDA;
		}
		
		SET_OLED_SCL;
		
		data = data << 1;
	}				
	
	SET_OLED_CS; //写完恢复CS引脚至高电平，在下一次置低前不允许再操作OLED
}

//更新显存到OLED
void OLED_Refresh(void) 
{
	uint8_t i, n;
	
	for (i = 0; i < 8; i++)
	{
		OLED_Write_Byte(0xb0 + i, OLED_CMD); //设置行起始地址
		OLED_Write_Byte(0x00, OLED_CMD);   //设置低列起始地址
		OLED_Write_Byte(0x10, OLED_CMD);   //设置高列起始地址
		for (n = 0; n < 128; n++)
		{
			OLED_Write_Byte(OLED_GRAM[n][i], OLED_DATA); //将缓存刷新到OLED屏幕上
		}
	}
}

//OLED清屏，分两步：1.清空显存OLED_GRAM；2.将显存OLED_GRAM内容刷新到OLED屏幕上
void OLED_Clear(void) 
{
	uint8_t i, n;
	for (i = 0; i < 8; i++)
	{
		for(n = 0; n < 128; n++)
		{
			OLED_GRAM[n][i] = 0;//清除所有数据
		}
	}
	
	OLED_Refresh();//更新显示
}

//填充OLED，分两步：1.显存OLED_GRAM全部置1；2.将显存OLED_GRAM内容刷新到OLED屏幕上
void OLED_Fill(void)
{
	uint8_t i, n;
	for (i = 0; i < 8; i++)
	{
		for(n = 0; n < 128; n++)
		{
			OLED_GRAM[n][i] = 0xFF; //将所有点置1
		}
	}
	
	OLED_Refresh();//更新显示
}

//反显函数
void OLED_ColorTurn(uint8_t i)
{
	if (i == 0)
	{
		OLED_Write_Byte(0xA6,OLED_CMD);//正常显示
	}
	else if (i == 1)
	{
		OLED_Write_Byte(0xA7,OLED_CMD);//反色显示
	}
}

//屏幕旋转180度
void OLED_DisplayTurn(uint8_t i)
{
	if (i == 0)
	{
		OLED_Write_Byte(0xC8,OLED_CMD);//正常显示
		OLED_Write_Byte(0xA1,OLED_CMD);
	}
	else if (i == 1)
	{
		OLED_Write_Byte(0xC0,OLED_CMD);//反转显示
		OLED_Write_Byte(0xA0,OLED_CMD);
	}
}

//开启OLED显示 
void OLED_DisPlay_On(void)
{
	OLED_Write_Byte(0x8D, OLED_CMD);//电荷泵使能
	OLED_Write_Byte(0x14, OLED_CMD);//开启电荷泵
	OLED_Write_Byte(0xAF, OLED_CMD);//点亮屏幕
}

//关闭OLED显示 
void OLED_DisPlay_Off(void)
{
	OLED_Write_Byte(0x8D, OLED_CMD);//电荷泵使能
	OLED_Write_Byte(0x10, OLED_CMD);//关闭电荷泵
	OLED_Write_Byte(0xAE, OLED_CMD);//关闭屏幕
}

// OLED 画点函数 只写入显存OLED_GRAM 不刷新OLED
// x : 0~127
// y : 0~63
// t : 1 填充 0,清空	
void OLED_DrawPoint(uint8_t x,uint8_t y,uint8_t t)
{
	uint8_t i, m, n;
	
	i = y / 8; // 求出y坐标对应的字节数
	m = y % 8; // 求出y坐标对应的位数
	n = 1 << m; // 位数转为二进制数
	if ( t ) // 将该点的缓存写1，并且不影响同一byte中其他点
	{
		OLED_GRAM[x][i] = OLED_GRAM[x][i] | n;
	}
	else // 将该点的缓存写0，并且不影响同一byte中其他点
	{
		OLED_GRAM[x][i] =~ OLED_GRAM[x][i];
		OLED_GRAM[x][i] |= n;
		OLED_GRAM[x][i] =~ OLED_GRAM[x][i];
	}
}

//画点后马上刷新OLED
void OLED_DrawPoint_Refresh(uint8_t x,uint8_t y,uint8_t t)
{
	OLED_DrawPoint(x, y, y); // 写入缓存
	OLED_Refresh(); // 更新显示
}

//画线
//x1, y1:起点坐标	x2, y2:结束坐标		mode:是否反色画线
void OLED_DrawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t mode)
{
	uint16_t t; 
	int xerr = 0, yerr = 0, delta_x, delta_y, distance;
	int incx, incy, uRow, uCol;
	delta_x = x2 - x1; //计算坐标增量 
	delta_y = y2 - y1;
	uRow = x1;//画线起点坐标
	uCol = y1;
	if (delta_x > 0) //设置单步方向 
	{
		incx = 1; 
	}		
	else if (delta_x == 0) //垂直线 
	{
		incx=0;
	}
	else 
	{
		incx = -1;
		delta_x = -delta_x;
	}
	
	if (delta_y > 0)
	{
		incy = 1;
	}
	else if (delta_y == 0) //水平线 
	{
		incy = 0;
	}
	else 
	{
		incy = -1;
		delta_y = -delta_y;
	}
	
	if (delta_x > delta_y) //选取基本增量坐标轴 
	{
		distance = delta_x; 
	}
	else 
	{
		distance = delta_y;
	}
		
	for (t = 0; t < distance + 1; t++)
	{
		OLED_DrawPoint(uRow, uCol, mode);//画点
		xerr += delta_x;
		yerr += delta_y;
		if (xerr > distance)
		{
			xerr -= distance;
			uRow += incx;
		}
		if (yerr > distance)
		{
			yerr -= distance;
			uCol += incy;
		}
	}
}

//画点后马上刷新OLED
void OLED_DrawLine_Refresh(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t mode)
{
	OLED_DrawLine(x1, y1, x2, y2, mode); // 写入缓存
	OLED_Refresh(); // 更新显示
}

//x,y:圆心坐标		r:圆的半径
void OLED_DrawCircle(uint8_t x, uint8_t y, uint8_t radius)
{
	int a, b, num;
    a = 0;
    b = radius;
    while (2 * b * b >= radius * radius)      
    {
        OLED_DrawPoint(x + a, y - b, 1);
        OLED_DrawPoint(x - a, y - b, 1);
        OLED_DrawPoint(x - a, y + b, 1);
        OLED_DrawPoint(x + a, y + b, 1);
 
        OLED_DrawPoint(x + b, y + a, 1);
        OLED_DrawPoint(x + b, y - a, 1);
        OLED_DrawPoint(x - b, y - a, 1);
        OLED_DrawPoint(x - b, y + a, 1);
        
        a++;
        num = (a * a + b * b) - radius * radius;//计算画的点离圆心的距离
        if (num > 0)
        {
            b--;
            a--;
        }
    }
}

//画圆后马上刷新OLED
void OLED_DrawCircle_Refresh(uint8_t x, uint8_t y, uint8_t radius)
{
	OLED_DrawCircle(x, y, radius); // 写入缓存
	OLED_Refresh(); // 更新显示
}

//在指定位置显示一个字符,包括部分字符
//x:0~127	y:0~63	size1:选择字体 6x8/6x12/8x16/12x24	mode:0,反色显示;1,正常显示
void OLED_ShowChar(uint8_t x, uint8_t y, uint8_t chr, uint8_t size1, uint8_t mode)
{
	uint8_t i, m, temp, size2, chr1;
	uint8_t x0 = x, y0 = y;
	if (size1 == 8)
	{
		size2 = 6;
	}
	else //得到字体一个字符对应点阵集所占的字节数
	{
		size2 = (size1 / 8 + ( (size1 % 8) ? 1 : 0) ) * ( size1 / 2 );  
	}
		
	chr1 = chr - ' ';  //计算偏移后的值
	
	for (i = 0; i < size2; i++)
	{
		if (size1 == 8) //调用0806字体
		{
			temp = asc2_0806[chr1][i];
		} 
		else if (size1 == 12) //调用1206字体
        {
			temp = asc2_1206[chr1][i];
		} 
		else if (size1 == 16) //调用1608字体
        {
			temp = asc2_1608[chr1][i];
		} 
		else if(size1==24) //调用2412字体
        {
			temp = asc2_2412[chr1][i];
		} 
		else
		{
			return;
		}
			
		for (m = 0; m < 8; m++)
		{
			if (temp&0x01)
			{
				OLED_DrawPoint(x, y, mode);
			}
			else 
			{
				OLED_DrawPoint(x, y, !mode);
			}
			temp >>= 1;
			y++;
		}
		x++;
		if( (size1 != 8 ) && ( (x - x0) == size1 / 2 ) )
		{
			x = x0;
			y0 = y0 + 8;
		}
		y = y0;
  }
}

//写字符后马上刷新OLED
void OLED_ShowChar_Refresh(uint8_t x, uint8_t y, uint8_t chr, uint8_t size1, uint8_t mode)
{
	OLED_ShowChar(x, y, chr, size1, mode);// 写入缓存
	OLED_Refresh(); // 更新显示
}

//显示字符串
//x,y:起点坐标  	size1:字体大小 		*chr:字符串起始地址 	mode:0,反色显示;1,正常显示
void OLED_ShowString(uint8_t x, uint8_t y, uint8_t *chr, uint8_t size1, uint8_t mode)
{
	while((*chr>=' ')&&(*chr<='~'))//判断是不是非法字符!
	{
		OLED_ShowChar(x, y, *chr, size1, mode);
		if(size1 == 8)
		{
			x += 6;
		}
		else 
		{
			x += size1 / 2;
		}
		chr++;
	}
}

//写字符串后马上刷新OLED
void OLED_ShowString_Refresh(uint8_t x, uint8_t y, uint8_t *chr, uint8_t size1, uint8_t mode)
{
	OLED_ShowString(x, y, chr, size1, mode);
	OLED_Refresh(); // 更新显示
}

//显示汉字
//x,y:起点坐标		num:汉字对应的序号		mode:0,反色显示;1,正常显示
void OLED_ShowChinese(uint8_t x, uint8_t y, uint8_t num, uint8_t size1, uint8_t mode)
{
	uint8_t m, temp;
	uint8_t x0 = x, y0 = y;
	uint16_t i, size3 = (size1 / 8 + ( (size1%8) ? 1 : 0 )) * size1;  //得到字体一个字符对应点阵集所占的字节数
	for (i = 0; i < size3; i++)
	{
		if (size1 == 16)
		{
			temp = Hzk1[num][i]; //调用16*16字体
		}
		else if (size1 == 24)
		{
			temp = Hzk2[num][i]; //调用24*24字体
		}
		else if(size1==32)  
		{
			temp = Hzk3[num][i]; //调用32*32字体
		}			
		else if(size1==64)
		{
			temp = Hzk4[num][i]; //调用64*64字体
		}
		else
		{
			return;
		}
		
		for (m = 0; m < 8; m++)
		{
			if (temp & 0x01)
			{
				OLED_DrawPoint(x, y, mode);
			}
			else
			{
				OLED_DrawPoint(x, y, !mode);
			}
			temp >>= 1;
			y++;
		}
		
		x++;
		if ( x - x0 == size1)
		{
			x = x0;
			y0 = y0 + 8;
		}
		y = y0;
	}
}

//显示汉字后马上刷新OLED
void OLED_ShowChinese_Refresh(uint8_t x, uint8_t y, uint8_t num, uint8_t size1, uint8_t mode)
{
	OLED_ShowChinese(x, y, num, size1, mode);
	OLED_Refresh(); // 更新显示
}

//x,y：起点坐标		sizex,sizey,图片长宽	BMP[]：要写入的图片数组		mode:0,反色显示;1,正常显示
void OLED_ShowPicture(uint8_t x, uint8_t y, uint8_t sizex, uint8_t sizey, uint8_t BMP[], uint8_t mode)
{
	uint16_t j = 0;
	uint8_t i, n, temp, m;
	uint8_t x0 = x, y0 = y;
	sizey = sizey / 8 + ( (sizey % 8) ? 1 : 0 );
	for (n = 0; n < sizey; n++)
	{
		for (i = 0; i < sizex; i++)
		{
			temp = BMP[j];
			j++;
			for (m = 0; m < 8; m++)
			{
				if (temp & 0x01)
				{
					OLED_DrawPoint(x,y,mode);
				}
				else
				{
					OLED_DrawPoint(x,y,!mode);
				}
				temp >>= 1;
				y++;
			}
			x++;
			if (x - x0 == sizex)
			{
				x = x0;
				y0 = y0+8;
			}
			y = y0;
		}
	}
}

//显示图片后马上刷新OLED
void OLED_ShowPicture_Refresh(uint8_t x, uint8_t y, uint8_t sizex, uint8_t sizey, uint8_t BMP[], uint8_t mode)
{
	OLED_ShowPicture(x, y, sizex, sizey, BMP, mode);
	OLED_Refresh(); // 更新显示
}
