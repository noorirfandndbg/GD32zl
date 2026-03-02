#ifndef _W25QXX_H_
#define _W25QXX_H_

#include <stdint.h>
#include "gd32l23x.h"

#define W25QXX_DUMMY_BYTE 0xA5

#define SPI0_CS_PORT	GPIOA
#define SPI0_CS_PIN		GPIO_PIN_15

#define SET_SPI0_CS		gpio_bit_set(SPI0_CS_PORT, SPI0_CS_PIN)
#define CLR_SPI0_CS		gpio_bit_reset(SPI0_CS_PORT, SPI0_CS_PIN)

typedef enum
{
	W25Q10 = 1,
	W25Q20,
	W25Q40,
	W25Q80,
	W25Q16,
	W25Q32,
	W25Q64,
	W25Q128,
	W25Q256,
	W25Q512,

} W25QXX_ID_t;

typedef struct
{
	W25QXX_ID_t ID;
	uint8_t UniqID[8];
	uint16_t PageSize;
	uint32_t PageCount;
	uint32_t SectorSize;
	uint32_t SectorCount;
	uint32_t BlockSize;
	uint32_t BlockCount;
	uint32_t CapacityInKiloByte;
	uint8_t StatusRegister1;
	uint8_t StatusRegister2;
	uint8_t StatusRegister3;
	uint8_t Lock;

} w25qxx_t;

void SPI0_Init(void);
uint16_t W25qxx_Spi(uint8_t data);
uint32_t W25qxx_ReadID(void);
void W25qxx_ReadUniqID(void);
void W25qxx_WriteEnable(void);
void W25qxx_WriteDisable(void);
uint8_t W25qxx_ReadStatusRegister(uint8_t SelectStatusRegister_1_2_3);
void W25qxx_WaitForWriteEnd(void);
void W25qxx_WriteStatusRegister(uint8_t SelectStatusRegister_1_2_3, uint8_t Data);
bool W25qxx_Init(void);
void W25qxx_EraseChip(void);
void W25qxx_EraseSector(uint32_t SectorAddr);
void W25qxx_EraseBlock(uint32_t BlockAddr);

void W25qxx_ReadByte(uint8_t *pBuffer, uint32_t Bytes_Address);
void W25qxx_WritePage(uint8_t *pBuffer, uint32_t Page_Address, uint32_t OffsetInByte, uint32_t NumByteToWrite_up_to_PageSize);

#endif
