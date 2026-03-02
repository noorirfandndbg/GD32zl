#include "gd32l23x.h"
#include <stdio.h>
#include "w25qxx.h"
#include "systick.h"

#define _W25QXX_DEBUG (1)

w25qxx_t w25qxx;

void SPI0_Init(void)
{
	spi_parameter_struct spi_init_struct; // 定义SPI参数结构体
	
	rcu_periph_clock_enable(RCU_GPIOA); // 使能GPIOA时钟，SPI0对应的PA15引脚在GPIOA
	rcu_periph_clock_enable(RCU_GPIOB); // 使能GPIOA时钟，SPI0对应的PB3/PB4/PB5引脚在GPIOB
	rcu_periph_clock_enable(RCU_SPI0); // 使能SPI0时钟

	gpio_af_set(GPIOB, GPIO_AF_5, GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5); //将PB3/PB4/PB5配置为AF_0(SPI)
	gpio_mode_set(GPIOB, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5); //将PB3/PB4/PB5配置为复用模式，浮空
	gpio_output_options_set(GPIOB, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5); //将PB3/PB4/PB5配置为推挽模式，IO速率50MHz
	
	gpio_mode_set(SPI0_CS_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, SPI0_CS_PIN); //将SPI0_CS_PORT(PA15)置为复用模式，浮空
    gpio_output_options_set(SPI0_CS_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, SPI0_CS_PIN); //将SPI0_CS_PORT(PA15)配置为推挽模式，IO速率50MHz
	
	spi_i2s_deinit(SPI0); // 复位外设SPI0至默认参数
	spi_struct_para_init(&spi_init_struct); // 初始化SPI参数结构体（spi_init_struct）
	
	spi_init_struct.trans_mode = SPI_TRANSMODE_FULLDUPLEX; // 传输模式=全双工模式
	spi_init_struct.device_mode = SPI_MASTER; // 将GD32设置位SPI主机
	spi_init_struct.frame_size = SPI_FRAMESIZE_8BIT; // 每帧大小=8位
	spi_init_struct.clock_polarity_phase = SPI_CK_PL_LOW_PH_1EDGE; // 极性=低电平 且 奇数边沿采集数据	模式0
	spi_init_struct.nss = SPI_NSS_SOFT; // 软件NSS
	spi_init_struct.prescale = SPI_PSC_32; // 主频4分频，GD32E230主频72M，SPI0主频最高18M
	spi_init_struct.endian = SPI_ENDIAN_MSB; // 传输时高位在前
	spi_init(SPI0, &spi_init_struct); // 用配置好的SPI参数结构体对SPI0进行初始化
	
	spi_fifo_access_size_config(SPI0, SPI_BYTE_ACCESS); //字节访问
	
	spi_enable(SPI0); // 使能SPI0
}

// 将GD32的SPI0写+读命令封装到W25QXX的SPI函数，后续直接对W25QXX器件进行操作
uint16_t W25qxx_Spi(uint8_t data)
{
	uint16_t ret;
	while(RESET == spi_i2s_flag_get(SPI0, SPI_FLAG_TBE));
	spi_i2s_data_transmit(SPI0, data);
	while(RESET == spi_i2s_flag_get(SPI0, SPI_FLAG_RBNE));
	ret = spi_i2s_data_receive(SPI0);
	return ret;
}

unsigned char W25qxx_receive_buffer(unsigned char *buf, unsigned short len)
{			  	      
    while (len--)//开始接收数据
    {
        *buf = W25qxx_Spi(W25QXX_DUMMY_BYTE);
        buf++;
    }
	
    return 0;//读取成功
}

unsigned char W25qxx_send_buffer(uint32_t spi_periph, unsigned char *buf, int length)
{	
	for (int i = 0; i < length; i++)
	{
		spi_i2s_data_transmit(spi_periph, buf[i]);
	}
    
    return 0;//写入成功
}

// 读取W25QXX的生产商ID
uint32_t W25qxx_ReadID(void)
{
	uint32_t Temp = 0, Temp0 = 0, Temp1 = 0, Temp2 = 0;
	CLR_SPI0_CS;
	W25qxx_Spi(0x9F);
	Temp0 = W25qxx_Spi(W25QXX_DUMMY_BYTE);
	Temp1 = W25qxx_Spi(W25QXX_DUMMY_BYTE);
	Temp2 = W25qxx_Spi(W25QXX_DUMMY_BYTE);
	Temp = (Temp0 << 16) | (Temp1 << 8) | Temp2;
	SET_SPI0_CS;
	return Temp;
}

// 读取W25QXX的UID，唯一ID
void W25qxx_ReadUniqID(void)
{
	CLR_SPI0_CS;
	W25qxx_Spi(0x4B);
	for (uint8_t i = 0; i < 4; i++)
		W25qxx_Spi(W25QXX_DUMMY_BYTE);
	for (uint8_t i = 0; i < 8; i++)
		w25qxx.UniqID[i] = W25qxx_Spi(W25QXX_DUMMY_BYTE);
	SET_SPI0_CS;
}

// W25QXX写使能
void W25qxx_WriteEnable(void)
{
	CLR_SPI0_CS;
	W25qxx_Spi(0x06);
	SET_SPI0_CS;
	delay_1ms(1);
}

// W25QXX写失能
void W25qxx_WriteDisable(void)
{
	CLR_SPI0_CS;
	W25qxx_Spi(0x04);
	SET_SPI0_CS;
	delay_1ms(1);
}


//读取W25QXX的状态寄存器
//BIT7 6 5 4 3 2 1 0
//SPR RV TB BP2 BP1 BP0 WEL BUSY
//SPR：默认0，状态寄存器保护位，配合wp使用
//TB，BP2，BP1,BP0:FLASH区域写保护设置
//WEL:写使能锁定
//BUSY：忙标记为（1，忙；0，空闲）
uint8_t W25qxx_ReadStatusRegister(uint8_t SelectStatusRegister_1_2_3)
{
	uint8_t status = 0;
	CLR_SPI0_CS;
	if (SelectStatusRegister_1_2_3 == 1)
	{
		W25qxx_Spi(0x05);
		status = W25qxx_Spi(W25QXX_DUMMY_BYTE);
		w25qxx.StatusRegister1 = status;
	}
	else if (SelectStatusRegister_1_2_3 == 2)
	{
		W25qxx_Spi(0x35);
		status = W25qxx_Spi(W25QXX_DUMMY_BYTE);
		w25qxx.StatusRegister2 = status;
	}
	else
	{
		W25qxx_Spi(0x15);
		status = W25qxx_Spi(W25QXX_DUMMY_BYTE);
		w25qxx.StatusRegister3 = status;
	}
	SET_SPI0_CS;
	
#if (_W25QXX_DEBUG == 1)
	printf("SelectStatusRegister_1_2_3 = %d, status = 0x%02x\r\n", SelectStatusRegister_1_2_3, status);
#endif	
	
	return status;
}

//写W25QXX状态寄存器
//只有SPR,TB,BP2,BP1,BP0(bit 7,5,4,3,2)可以写
void W25qxx_WriteStatusRegister(uint8_t SelectStatusRegister_1_2_3, uint8_t Data)
{
	CLR_SPI0_CS;
	if (SelectStatusRegister_1_2_3 == 1)
	{
		W25qxx_Spi(0x01);
		w25qxx.StatusRegister1 = Data;
	}
	else if (SelectStatusRegister_1_2_3 == 2)
	{
		W25qxx_Spi(0x31);
		w25qxx.StatusRegister2 = Data;
	}
	else
	{
		W25qxx_Spi(0x11);
		w25qxx.StatusRegister3 = Data;
	}
	W25qxx_Spi(Data);
	SET_SPI0_CS;
}

// 等待W25QXX器件写操作完成
void W25qxx_WaitForWriteEnd(void)
{
	delay_1ms(1);
	CLR_SPI0_CS;
	W25qxx_Spi(0x05);
	do
	{
		w25qxx.StatusRegister1 = W25qxx_Spi(W25QXX_DUMMY_BYTE);
		delay_1ms(1);
	} while ((w25qxx.StatusRegister1 & 0x01) == 0x01);
	SET_SPI0_CS;
}

// W25QXX初始化，读取W25QXX内部信息，包括大小和ID，并且将w25qxx结构体初始化
bool W25qxx_Init(void)
{
	w25qxx.Lock = 1;
	delay_1ms(100);
	CLR_SPI0_CS;
	delay_1ms(100);
	uint32_t id;
#if (_W25QXX_DEBUG == 1)
	printf("w25qxx Init Begin...\r\n");
#endif
	id = W25qxx_ReadID();

#if (_W25QXX_DEBUG == 1)
	printf("w25qxx ID:0x%X\r\n", id);
#endif
	switch (id & 0x000000FF)
	{
	case 0x20: // 	w25q512
		w25qxx.ID = W25Q512;
		w25qxx.BlockCount = 1024;
#if (_W25QXX_DEBUG == 1)
		printf("w25qxx Chip: w25q512\r\n");
#endif
		break;
	case 0x19: // 	w25q256
		w25qxx.ID = W25Q256;
		w25qxx.BlockCount = 512;
#if (_W25QXX_DEBUG == 1)
		printf("w25qxx Chip: w25q256\r\n");
#endif
		break;
	case 0x18: // 	w25q128
		w25qxx.ID = W25Q128;
		w25qxx.BlockCount = 256;
#if (_W25QXX_DEBUG == 1)
		printf("w25qxx Chip: w25q128\r\n");
#endif
		break;
	case 0x17: //	w25q64
		w25qxx.ID = W25Q64;
		w25qxx.BlockCount = 128;
#if (_W25QXX_DEBUG == 1)
		printf("w25qxx Chip: w25q64\r\n");
#endif
		break;
	case 0x16: //	w25q32
		w25qxx.ID = W25Q32;
		w25qxx.BlockCount = 64;
#if (_W25QXX_DEBUG == 1)
		printf("w25qxx Chip: w25q32\r\n");
#endif
		break;
	case 0x15: //	w25q16
		w25qxx.ID = W25Q16;
		w25qxx.BlockCount = 32;
#if (_W25QXX_DEBUG == 1)
		printf("w25qxx Chip: w25q16\r\n");
#endif
		break;
	case 0x14: //	w25q80
		w25qxx.ID = W25Q80;
		w25qxx.BlockCount = 16;
#if (_W25QXX_DEBUG == 1)
		printf("w25qxx Chip: w25q80\r\n");
#endif
		break;
	case 0x13: //	w25q40
		w25qxx.ID = W25Q40;
		w25qxx.BlockCount = 8;
#if (_W25QXX_DEBUG == 1)
		printf("w25qxx Chip: w25q40\r\n");
#endif
		break;
	case 0x12: //	w25q20
		w25qxx.ID = W25Q20;
		w25qxx.BlockCount = 4;
#if (_W25QXX_DEBUG == 1)
		printf("w25qxx Chip: w25q20\r\n");
#endif
		break;
	case 0x11: //	w25q10
		w25qxx.ID = W25Q10;
		w25qxx.BlockCount = 2;
#if (_W25QXX_DEBUG == 1)
		printf("w25qxx Chip: w25q10\r\n");
#endif
		break;
	default:
#if (_W25QXX_DEBUG == 1)
		printf("w25qxx Unknown ID\r\n");
#endif
		w25qxx.Lock = 0;
		return FALSE;
	}
	w25qxx.PageSize = 256;
	w25qxx.SectorSize = 0x1000;
	w25qxx.SectorCount = w25qxx.BlockCount * 16;
	w25qxx.PageCount = (w25qxx.SectorCount * w25qxx.SectorSize) / w25qxx.PageSize;
	w25qxx.BlockSize = w25qxx.SectorSize * 16;
	w25qxx.CapacityInKiloByte = (w25qxx.SectorCount * w25qxx.SectorSize) / 1024;
	W25qxx_ReadUniqID();
	W25qxx_ReadStatusRegister(1);
	W25qxx_ReadStatusRegister(2);
	W25qxx_ReadStatusRegister(3);
#if (_W25QXX_DEBUG == 1)
	printf("w25qxx Page Size: %d Bytes\r\n", w25qxx.PageSize);
	printf("w25qxx Page Count: %d\r\n", w25qxx.PageCount);
	printf("w25qxx Sector Size: %d Bytes\r\n", w25qxx.SectorSize);
	printf("w25qxx Sector Count: %d\r\n", w25qxx.SectorCount);
	printf("w25qxx Block Size: %d Bytes\r\n", w25qxx.BlockSize);
	printf("w25qxx Block Count: %d\r\n", w25qxx.BlockCount);
	printf("w25qxx Capacity: %d KiloBytes\r\n", w25qxx.CapacityInKiloByte);
	printf("w25qxx Init Done\r\n");
#endif
	w25qxx.Lock = 0;
	return TRUE;
}

// W25QXX整片擦除
void W25qxx_EraseChip(void)
{
	delay_1ms(1);
	w25qxx.Lock = 1;
#if (_W25QXX_DEBUG == 1)
	uint64_t StartTime = get_systick_value();
	printf("w25qxx EraseChip Begin...\r\n");
#endif
	W25qxx_WriteEnable();
	CLR_SPI0_CS;
	W25qxx_Spi(0xC7);
	SET_SPI0_CS;
	W25qxx_WaitForWriteEnd();
#if (_W25QXX_DEBUG == 1)
	printf("w25qxx EraseBlock done after %lld ms!\r\n", get_systick_value() - StartTime);
#endif
	delay_1ms(10);
	w25qxx.Lock = 0;
}

// W25QXX擦除某个Sector
void W25qxx_EraseSector(uint32_t SectorAddr)
{
	while (w25qxx.Lock == 1)
		delay_1ms(1);
	w25qxx.Lock = 1;
#if (_W25QXX_DEBUG == 1)
	uint64_t StartTime = get_systick_value();
	printf("w25qxx EraseSector %d Begin...\r\n", SectorAddr);
#endif
	W25qxx_WaitForWriteEnd();
	SectorAddr = SectorAddr * w25qxx.SectorSize;
	W25qxx_WriteEnable();
	CLR_SPI0_CS;
	if (w25qxx.ID >= W25Q256)
	{
		W25qxx_Spi(0x21);
		W25qxx_Spi((SectorAddr & 0xFF000000) >> 24);
	}
	else
	{
		W25qxx_Spi(0x20);
	}
	W25qxx_Spi((SectorAddr & 0xFF0000) >> 16);
	W25qxx_Spi((SectorAddr & 0xFF00) >> 8);
	W25qxx_Spi(SectorAddr & 0xFF);
	SET_SPI0_CS;
	W25qxx_WaitForWriteEnd();
#if (_W25QXX_DEBUG == 1)
	printf("w25qxx EraseSector done after %lld ms\r\n", get_systick_value() - StartTime);
#endif
	delay_1ms(1);
	w25qxx.Lock = 0;
}

//W25QXX擦除某个Block
void W25qxx_EraseBlock(uint32_t BlockAddr)
{
	while (w25qxx.Lock == 1)
		delay_1ms(1);
	w25qxx.Lock = 1;
#if (_W25QXX_DEBUG == 1)
	printf("w25qxx EraseBlock %d Begin...\r\n", BlockAddr);
	delay_1ms(100);
	uint64_t StartTime = get_systick_value();
#endif
	W25qxx_WaitForWriteEnd();
	BlockAddr = BlockAddr * w25qxx.SectorSize * 16;
	W25qxx_WriteEnable();
	CLR_SPI0_CS;
	if (w25qxx.ID >= W25Q256)
	{
		W25qxx_Spi(0xDC);
		W25qxx_Spi((BlockAddr & 0xFF000000) >> 24);
	}
	else
	{
		W25qxx_Spi(0xD8);
	}
	W25qxx_Spi((BlockAddr & 0xFF0000) >> 16);
	W25qxx_Spi((BlockAddr & 0xFF00) >> 8);
	W25qxx_Spi(BlockAddr & 0xFF);
	SET_SPI0_CS;
	W25qxx_WaitForWriteEnd();
#if (_W25QXX_DEBUG == 1)
	printf("w25qxx EraseBlock done after %lld ms\r\n", get_systick_value() - StartTime);
	delay_1ms(100);
#endif
	delay_1ms(1);
	w25qxx.Lock = 0;
}

// page_addr转sector_addr
uint32_t W25qxx_PageToSector(uint32_t PageAddress)
{
	return ((PageAddress * w25qxx.PageSize) / w25qxx.SectorSize);
}

// page_addr转block_addr
uint32_t W25qxx_PageToBlock(uint32_t PageAddress)
{
	return ((PageAddress * w25qxx.PageSize) / w25qxx.BlockSize);
}

// sector_addr转block_addr
uint32_t W25qxx_SectorToBlock(uint32_t SectorAddress)
{
	return ((SectorAddress * w25qxx.SectorSize) / w25qxx.BlockSize);
}

// sector_addr转page_addr
uint32_t W25qxx_SectorToPage(uint32_t SectorAddress)
{
	return (SectorAddress * w25qxx.SectorSize) / w25qxx.PageSize;
}

// block_addr转page_addr
uint32_t W25qxx_BlockToPage(uint32_t BlockAddress)
{
	return (BlockAddress * w25qxx.BlockSize) / w25qxx.PageSize;
}

void W25qxx_WritePage(uint8_t *pBuffer, uint32_t Page_Address, uint32_t OffsetInByte, uint32_t NumByteToWrite_up_to_PageSize)
{
	while (w25qxx.Lock == 1)
		delay_1ms(1);
	w25qxx.Lock = 1;
	if (((NumByteToWrite_up_to_PageSize + OffsetInByte) > w25qxx.PageSize) || (NumByteToWrite_up_to_PageSize == 0))
		NumByteToWrite_up_to_PageSize = w25qxx.PageSize - OffsetInByte;
	if ((OffsetInByte + NumByteToWrite_up_to_PageSize) > w25qxx.PageSize)
		NumByteToWrite_up_to_PageSize = w25qxx.PageSize - OffsetInByte;
#if (_W25QXX_DEBUG == 1)
	printf("w25qxx WritePage:%d, Offset:%d ,Writes %d Bytes, begin...\r\n", Page_Address, OffsetInByte, NumByteToWrite_up_to_PageSize);
	delay_1ms(100);
	uint32_t StartTime = get_systick_value();
#endif
	W25qxx_WaitForWriteEnd();
	W25qxx_WriteEnable();
	CLR_SPI0_CS;
	Page_Address = (Page_Address * w25qxx.PageSize) + OffsetInByte;
	if (w25qxx.ID >= W25Q256)
	{
		W25qxx_Spi(0x12);
		W25qxx_Spi((Page_Address & 0xFF000000) >> 24);
	}
	else
	{
		W25qxx_Spi(0x02);
	}
	W25qxx_Spi((Page_Address & 0xFF0000) >> 16);
	W25qxx_Spi((Page_Address & 0xFF00) >> 8);
	W25qxx_Spi(Page_Address & 0xFF);
	W25qxx_send_buffer(SPI0, pBuffer, NumByteToWrite_up_to_PageSize);
	SET_SPI0_CS;
	W25qxx_WaitForWriteEnd();
#if (_W25QXX_DEBUG == 1)
	StartTime = get_systick_value() - StartTime;
	for (uint32_t i = 0; i < NumByteToWrite_up_to_PageSize; i++)
	{
		if ((i % 8 == 0) && (i > 2))
		{
			printf("\r\n");
			delay_1ms(10);
		}
		printf("0x%02X,", pBuffer[i]);
	}
	printf("\r\n");
	printf("w25qxx WritePage done after %d ms\r\n", StartTime);
	delay_1ms(100);
#endif
	delay_1ms(1);
	w25qxx.Lock = 0;
}

//###################################################################################################################
void W25qxx_ReadByte(uint8_t *pBuffer, uint32_t Bytes_Address)
{
	while (w25qxx.Lock == 1)
		delay_1ms(1);
	w25qxx.Lock = 1;
#if (_W25QXX_DEBUG == 1)
	uint32_t StartTime = get_systick_value();
	printf("w25qxx ReadByte at address %d begin...\r\n", Bytes_Address);
#endif
	CLR_SPI0_CS;

	if (w25qxx.ID >= W25Q256)
	{
		W25qxx_Spi(0x0C);
		W25qxx_Spi((Bytes_Address & 0xFF000000) >> 24);
	}
	else
	{
		W25qxx_Spi(0x03);
	}
	W25qxx_Spi((Bytes_Address & 0xFF0000) >> 16);
	W25qxx_Spi((Bytes_Address & 0xFF00) >> 8);
	W25qxx_Spi(Bytes_Address & 0xFF);
	*pBuffer = W25qxx_Spi(W25QXX_DUMMY_BYTE);
	SET_SPI0_CS;
#if (_W25QXX_DEBUG == 1)
	printf("w25qxx ReadByte 0x%02X done after %lld ms\r\n", *pBuffer, get_systick_value() - StartTime);
#endif
	w25qxx.Lock = 0;
}
