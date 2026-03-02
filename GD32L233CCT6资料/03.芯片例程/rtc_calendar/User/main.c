/*!
    \file    main.c
    \brief   rtc_calendar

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

ErrStatus status;

void rtc_config(void)
{
	rcu_periph_clock_enable(RCU_PMU); //打开LXTAL需要设置备份域寄存器(RCU_BDCTL)，因此需要打开备份域时钟
	rcu_periph_clock_enable(RCU_BKP);
	pmu_backup_write_enable(); //允许备份域寄存器写操作
	
	rcu_osci_on(RCU_LXTAL); //打开振荡器（外部低速晶振）
	status = rcu_osci_stab_wait(RCU_LXTAL); //等待振荡器稳定标志位 或 振荡器起振超时（外部低速晶振）
	rcu_rtc_clock_config(RCU_RTCSRC_LXTAL); //配置RTC时钟源，这里选外部低速晶振。其余还有内部40K时钟和外部高速晶振128分频后的时钟

    rcu_periph_clock_enable(RCU_RTC); //打开RTC时钟
    rtc_register_sync_wait(); //等待RTC寄存器（RTC_CNTx/RTC_ALRMx/RTC_PSCx）与RTC的APB时钟同步
	
	rtc_parameter_struct rtc_initpara;
	
    rtc_initpara.factor_asyn = 0x7F;
    rtc_initpara.factor_syn = 0xFF; // RTC频率 = LXTAL频率 / ( 1 + prescaler_a ) / ( 1 + prescaler_s ) = 32768Hz / 256 / 128 = 1Hz
    rtc_initpara.year = 0x16;
    rtc_initpara.day_of_week = RTC_SATURDAY;
    rtc_initpara.month = RTC_APR;
    rtc_initpara.date = 0x30;
    rtc_initpara.display_format = RTC_24HOUR;
    rtc_initpara.am_pm = RTC_AM;

    rtc_init(&rtc_initpara); //初始化RTC模块
}

int main(void)
{
    rtc_config(); //可以打开KEIL调试窗口RTC模块观察时间寄存器变化

    while (1);
}
