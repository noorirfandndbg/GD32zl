#include "gd32l23x.h"
#include "spi_sdcard.h"
#include "systick.h"

unsigned char sdcard_type; //SD卡的类型 

//取消选择,释放SPI总线
void sdcard_disselect(void)
{
	SET_SDCARD_CS;
	sdcard_spi_read_write_byte(0xFF);//提供额外的8个时钟
}

//等待SD卡准备好
//返回值:0,准备好了;其他,错误代码
unsigned char sdcard_wait_ready(void)
{
	unsigned int t = 0;
	do
	{
		if(sdcard_spi_read_write_byte(0xFF)==0xFF)//OK
		{
			return 0;
		}
		t++;		  	
	}while(t < 0xFFFFFF);//等待 
	return 1;
}

//选择sd卡,并且等待卡准备OK
//返回值：0,成功;
//返回值：1,失败;
unsigned char sdcard_select(void)
{
	CLR_SDCARD_CS;
	if( sdcard_wait_ready() == 0 )
	{
		return 0;//等待成功
	}
     
	sdcard_disselect();
	return 1;//等待失败
}

//data:要写入的数据
//返回值:读到的数据
unsigned char sdcard_spi_read_write_byte(unsigned char data)
{
	unsigned char ret;
	while(RESET == spi_i2s_flag_get(SPI0, SPI_FLAG_TBE));
	spi_i2s_data_transmit(SPI0, data);
	while(RESET == spi_i2s_flag_get(SPI0, SPI_FLAG_RBNE));
	ret = spi_i2s_data_receive(SPI0);
	return ret;
}

//向sd卡写入一个数据包的内容 512字节;
//buf:数据缓存区;
//cmd:指令;返回值:0,成功;
//其他,失败;	
unsigned char sdcard_send_block(unsigned char *buf, unsigned char cmd)
{	
	unsigned short t;		  	  
	if( sdcard_wait_ready() )
    {
        return 1;//等待准备失效
    }
        
	sdcard_spi_read_write_byte(cmd);
    
	if (cmd != 0xFD)//不是结束指令
	{
		for(t=0;t<512;t++)
        {
            sdcard_spi_read_write_byte(buf[t]); //提高速度,减少函数传参时间
        }
            
	    sdcard_spi_read_write_byte(0xFF);//忽略crc
	    sdcard_spi_read_write_byte(0xFF);
		t = sdcard_spi_read_write_byte(0xFF);//接收响应
		if( (t&0x1F) != 0x05)
        {
            return 2;//响应错误
        }
            							  					    
	}				
    
    return 0;//写入成功
}

//向SD卡发送一个命令;
//cmd命令;
//arg命令参数;
//crc校验值;
//返回值:SD卡返回的响应	
unsigned char sdcard_send_cmd(unsigned char cmd, unsigned int arg, unsigned char crc)	   
{
    unsigned char r1;	
	unsigned char Retry = 0; 
	
	sdcard_disselect();//取消上次片选
	if(sdcard_select())
	{
		return 0xFF;//片选失效 
	}
        
	//发送
    sdcard_spi_read_write_byte(cmd | 0x40);//分别写入命令
    sdcard_spi_read_write_byte(arg >> 24);
    sdcard_spi_read_write_byte(arg >> 16);
    sdcard_spi_read_write_byte(arg >> 8);
    sdcard_spi_read_write_byte(arg);	  
    sdcard_spi_read_write_byte(crc); 
	
	if(cmd == CMD12)
	{
		sdcard_spi_read_write_byte(0xff);//Skip a stuff byte when stop reading
	}
        
    //等待响应，或超时退出
	Retry=0x1F;
	do
	{
		r1 = sdcard_spi_read_write_byte(0xFF);
	}while((r1 & 0x80) && Retry--);	 
	
	//返回状态值
    return r1;
}	

//等待SD卡回应
//Response:要得到的回应值
//返回值:0,成功得到了该回应值
//其他,得到回应值失败
unsigned char sdcard_get_response(unsigned char response)
{
	unsigned short count = 0xFFF;//等待次数	  
    
	while ( (sdcard_spi_read_write_byte(0xFF)!=response) && count )
    {
        count--;//等待得到准确的回应
    }
        
    // count==0时，响应失败
    return count == 0 ? MSD_RESPONSE_FAILURE : MSD_RESPONSE_NO_ERROR;
}

//从sd卡读取一个数据包的内容
//buf:数据缓存区
//len:要读取的数据长度
//返回值:0,成功;其他,失败;	
unsigned char sdcard_receive_data(unsigned char *buf, unsigned short len)
{			  	  
	if(sdcard_get_response(0xFE))//等待SD卡发回数据起始令牌0xFE
    {
        return 1;
    }
        
    while (len--)//开始接收数据
    {
        *buf = sdcard_spi_read_write_byte(0xFF);
        buf++;
    }
    
    //下面是2个伪CRC（dummy CRC）
    sdcard_spi_read_write_byte(0xFF);
    sdcard_spi_read_write_byte(0xFF);									  					    
    return 0;//读取成功
}

//SPI硬件层初始化，使用SPI0
void sdcard_spi_init(void)
{
	rcu_periph_clock_enable(RCU_GPIOA); // 使能GPIOA时钟，SPI0对应的PA15引脚在GPIOA
	rcu_periph_clock_enable(RCU_GPIOB); // 使能GPIOA时钟，SPI0对应的PB3/PB4/PB5引脚在GPIOB
	rcu_periph_clock_enable(RCU_SPI0); // 使能SPI0时钟

	gpio_af_set(GPIOB, GPIO_AF_5, GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5); //将PB3/PB4/PB5配置为AF_0(SPI)
	gpio_mode_set(GPIOB, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5); //将PB3/PB4/PB5配置为复用模式，浮空
	gpio_output_options_set(GPIOB, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5); //将PB3/PB4/PB5配置为推挽模式，IO速率50MHz
	
	gpio_mode_set(SPI0_CS_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, SPI0_PIN_CS); //将SPI0_CS_PORT(PA15)置为复用模式，浮空
    gpio_output_options_set(SPI0_CS_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, SPI0_PIN_CS); //将SPI0_CS_PORT(PA15)配置为推挽模式，IO速率50MHz
	
	spi_parameter_struct spi_init_struct; // 定义SPI参数结构体
	
	spi_i2s_deinit(SPI0); // 复位外设SPI0至默认参数
	spi_struct_para_init(&spi_init_struct); // 初始化SPI参数结构体（spi_init_struct）
	
	spi_init_struct.trans_mode = SPI_TRANSMODE_FULLDUPLEX; // 传输模式=全双工模式
	spi_init_struct.device_mode = SPI_MASTER; // 将GD32设置位SPI主机
	spi_init_struct.frame_size = SPI_FRAMESIZE_8BIT; // 每帧大小=8位
	spi_init_struct.clock_polarity_phase = SPI_CK_PL_HIGH_PH_2EDGE; // 极性=高电平 且 偶数边沿采集数据	模式0
	spi_init_struct.nss = SPI_NSS_SOFT; // 软件NSS
	spi_init_struct.prescale = SPI_PSC_4; // 主频4分频，GD32E230主频72M，SPI0主频最高18M
	spi_init_struct.endian = SPI_ENDIAN_MSB; // 传输时高位在前
	spi_init(SPI0, &spi_init_struct); // 用配置好的SPI参数结构体对SPI0进行初始化
	
	spi_fifo_access_size_config(SPI0, SPI_BYTE_ACCESS); //字节访问
	
	spi_enable(SPI0); // 使能SPI0
	
	SET_SDCARD_CS;
}

//初始化SD卡
unsigned char SD_Initialize(void)
{
	unsigned char r1; // 存放SD卡的返回值
	unsigned char buf[4];
	unsigned short retry = 20;  // 用来进行超时计数
	
	sdcard_spi_init(); //初始化IO，硬件SPI
	
	for(unsigned char i = 0; i < 10; i++)
	{
		sdcard_spi_read_write_byte(0xFF);//发送最少74个脉冲
	}
	
	retry = 20;
	do
	{
		r1 = sdcard_send_cmd(CMD0, 0, 0x95);//进入IDLE状态
	}while ((r1 != 0x01) && retry--);
	
	sdcard_type = 0;//默认无卡
	
	if (r1 == 0x01)
	{
		if ( sdcard_send_cmd(CMD8, 0x1AA, 0x87) == 1) //SD V2.0
		{
			for (unsigned char i = 0; i < 4; i++)
			{
				buf[i]=sdcard_spi_read_write_byte(0xFF);	//Get trailing return value of R7 resp
			}
			
			if (buf[2] == 0x01 && buf[3] == 0xAA) //卡是否支持2.7~3.6V
			{
				retry=0xFFFE;
				do
				{
					sdcard_send_cmd(CMD55, 0, 0x01); //发送CMD55
					r1 = sdcard_send_cmd(CMD41, 0x40000000, 0x01); //发送CMD41
				}while (r1 && retry--);
				
				if (retry && sdcard_send_cmd(CMD58, 0, 0x01)==0)//鉴别SD2.0卡版本开始
				{
					for (unsigned char i = 0; i < 4; i++)
					{
						buf[i]=sdcard_spi_read_write_byte(0xFF);//得到OCR值
					}
					
					if (buf[0] & 0x40)
					{
						sdcard_type = SD_TYPE_V2HC; //检查CCS
					}
					else
					{
						sdcard_type = SD_TYPE_V2;
					}
				}
			}
		}
		else //SD V1.x/ MMC	V3
		{
			sdcard_send_cmd(CMD55, 0, 0x01); //发送CMD55
			r1 = sdcard_send_cmd(CMD41, 0, 0x01); //发送CMD41
			
			if (r1 <= 1)
			{
				sdcard_type = SD_TYPE_V1;
				retry = 0xFFFE;
				do //等待退出IDLE模式
				{
					sdcard_send_cmd(CMD55, 0, 0X01); //发送CMD55
					r1 = sdcard_send_cmd(CMD41, 0, 0X01);//发送CMD41
				}while(r1&&retry--);
			}
			else
			{
				sdcard_type = SD_TYPE_MMC; //MMC V3
				retry = 0xFFFE;
				do //等待退出IDLE模式
				{
					sdcard_send_cmd(CMD55, 0, 0x01);	//发送CMD55
					r1 = sdcard_send_cmd(CMD41, 0, 0x01);//发送CMD41
				}while (r1 && retry--);
			}
			
			if (retry == 0 || sdcard_send_cmd(CMD16, 512, 0X01) != 0)
			{
				sdcard_type = SD_TYPE_ERR;//错误的卡
			}
		}
	}
	
	sdcard_disselect();//取消片选
	
	if (sdcard_type)
	{
		return 0;
	}
	else if (r1)
	{
		return r1;
	}
        
	return 0xaa;//其他错误
}

//获取SD卡的CSD信息，包括容量和速度信息;
//*cid_data(存放CID的内存，至少16Byte);
//返回值:0：NO_ERR;1：错误	
unsigned char sdcard_get_csd(unsigned char *csd_data)
{
    unsigned char r1;	 
    r1 = sdcard_send_cmd(CMD9, 0, 0x01);//发CMD9命令，读CSD
    if (r1 == 0)
    {
        r1 = sdcard_receive_data(csd_data, 16);//接收16个字节的数据
    }
    	
	sdcard_disselect();//取消片选
    
    return r1 ? 1 : 0;
}  

//获取SD卡的总扇区数(扇区数)  
//返回值:0： 取容量出错  
//其他:SD卡的容量(扇区数/512字节)
unsigned int sdcard_get_sector_count(void)
{
    unsigned char csd[16];
    unsigned int capacity;  
    unsigned char n;
	unsigned short csize;  
    
	//取CSD信息，如果期间出错，返回0
    if (sdcard_get_csd(csd) !=0 ) 
    {
        return 0;
    }
        
    //如果为SDHC卡，按照下面方式计算
    if ( (csd[0] & 0xC0) == 0x40) //V2.00的卡
    {	
		csize = csd[9] + ((unsigned short)csd[8] << 8) + 1;
		capacity = (unsigned int)csize << 10;//得到扇区数	 		   
    }
    else //V1.XX的卡
    {	
		n = (csd[5] & 15) + ((csd[10] & 128) >> 7) + ((csd[9] & 3) << 1) + 2;
		csize = (csd[8] >> 6) + ((unsigned short)csd[7] << 2) + ((unsigned short)(csd[6] & 3) << 10) + 1;
		capacity= (unsigned int)csize << (n - 9);//得到扇区数   
    }
    
    return capacity;
}

//获取SD卡的CID信息，包括制造商信息;
//*cid_data(存放CID的内存，至少16Byte);
//返回值:0：NO_ERR;1：错误
unsigned char sdcard_get_cid(unsigned char *cid_data)
{
    unsigned char r1;	   
    //发CMD10命令，读CID
    r1 = sdcard_send_cmd(CMD10, 0, 0x01);
    if (r1 == 0x00)
    {
        r1 = sdcard_receive_data(cid_data, 16);//接收16个字节的数据	 
    }
		
	sdcard_disselect();//取消片选
    
    return r1 ? 1 : 0;
}

//读SD卡;
//buf:数据缓存区;
//sector:扇区;
//cnt:扇区数;
//返回值:0,ok;其他,失败.
unsigned char sdcard_read_disk(unsigned char *buf, unsigned int sector, unsigned char cnt)
{
	unsigned char r1;
	if (sdcard_type != SD_TYPE_V2HC)
    {
        sector <<= 9;//转换为字节地址
    }
        
	if (cnt == 1)
	{
		r1 = sdcard_send_cmd(CMD17, sector, 0x01); //读命令
		if (r1 == 0) //指令发送成功
		{
			r1 = sdcard_receive_data(buf,512);//接收512个字节	   
		}
	}
    else
	{
		r1 = sdcard_send_cmd(CMD18, sector, 0x01);//连续读命令
		do
		{
			r1 = sdcard_receive_data(buf, 512);//接收512个字节	 
			buf += 512;  
		}while(--cnt && r1==0); 	
        
		sdcard_send_cmd(CMD12,0,0X01);	//发送停止命令
	}   
	sdcard_disselect();//取消片选
	return r1;//
}

//写SD卡;
//buf:数据缓存区;
//sector:起始扇区;
//cnt:扇区数;
//返回值:0,ok;其他,失败.
unsigned char sdcard_write_disk(unsigned char *buf, unsigned int sector, unsigned char cnt)
{
	unsigned char r1;
	if (sdcard_type != SD_TYPE_V2HC)
    {
        sector *= 512;//转换为字节地址
    }
	if (cnt == 1)
	{
		r1=sdcard_send_cmd(CMD24, sector, 0x01);//读命令
		if(r1==0)//指令发送成功
		{
			r1 = sdcard_send_block(buf, 0xFE);//写512个字节	   
		}
	}
    else
	{
		if (sdcard_type != SD_TYPE_MMC)
		{
			sdcard_send_cmd(CMD55, 0, 0x01);	
			sdcard_send_cmd(CMD23, cnt, 0x01);//发送指令	
		}
 		r1 = sdcard_send_cmd(CMD25, sector, 0x01);//连续读命令
		if(r1==0)
		{
			do
			{
				r1 = sdcard_send_block(buf, 0xFC);//接收512个字节	 
				buf += 512;  
			}while(--cnt && r1==0);
			r1 = sdcard_send_block(0, 0xFD);//接收512个字节 
		}
	}   
	
    sdcard_disselect();//取消片选
	return r1;//
}	   
