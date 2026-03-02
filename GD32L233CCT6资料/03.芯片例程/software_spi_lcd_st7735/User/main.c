/*!
    \file    main.c
    \brief   software_spi_lcd_st7735

    \version 2022-09-20, V1.0.21, firmware for GD32L23X
	
	\author  广州市元芯电子有限公司
	\site    www.meta-mcu.cn
	\site    meta-mcu.taobao.com/
*/

/*
    Copyright (c) 2022, META-MCU Inc.

    Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice, this
       list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright notice,
       this list of conditions and the following disclaimer in the documentation
       and/or other materials provided with the distribution.
    3. Neither the name of the copyright holder nor the names of its contributors
       may be used to endorse or promote products derived from this software without
       specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
OF SUCH DAMAGE.
*/

#include "gd32l23x.h"
#include "systick.h"
#include "LCD_ST7735S.h"

int main(void)
{
	systick_config();
	
	lcdInit();
    lcdClear(0xF800);
	lcdClear(0x00f8);
	
	LCD_ShowString(4, 120, 120, 24, 24, (unsigned char *)"GD32L233CC", YELLOW, RED);
	GUI_sprintf_hz16x(32, 64, (unsigned char *)"欢迎使用", YELLOW, RED);
	GUI_sprintf_hz32x(0, 0, (unsigned char *)"欢迎使用", YELLOW, RED);
	
    while(1);
    return 0;
}
