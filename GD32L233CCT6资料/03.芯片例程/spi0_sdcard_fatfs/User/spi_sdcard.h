#ifndef _SPI_SDCARD_H
#define _SPI_SDCARD_H

/****************************************************************************************************************/
// SD卡类型定义  
#define SD_TYPE_ERR     0x00
#define SD_TYPE_MMC     0x01
#define SD_TYPE_V1      0x02
#define SD_TYPE_V2      0x04
#define SD_TYPE_V2HC    0x06	   
// SD卡指令表  	   
#define CMD0    0       //卡复位
#define CMD1    1
#define CMD8    8       //命令8 ，SEND_IF_COND
#define CMD9    9       //命令9 ，读CSD数据
#define CMD10   10      //命令10，读CID数据
#define CMD12   12      //命令12，停止数据传输
#define CMD16   16      //命令16，设置SectorSize 应返回0x00
#define CMD17   17      //命令17，读sector
#define CMD18   18      //命令18，读Multi sector
#define CMD23   23      //命令23，设置多sector写入前预先擦除N个block
#define CMD24   24      //命令24，写sector
#define CMD25   25      //命令25，写Multi sector
#define CMD41   41      //命令41，应返回0x00
#define CMD55   55      //命令55，应返回0x01
#define CMD58   58      //命令58，读OCR信息
#define CMD59   59      //命令59，使能/禁止CRC，应返回0x00
//数据写入回应字意义
#define MSD_DATA_OK                0x05
#define MSD_DATA_CRC_ERROR         0x0B
#define MSD_DATA_WRITE_ERROR       0x0D
#define MSD_DATA_OTHER_ERROR       0xFF
//SD卡回应标记字
#define MSD_RESPONSE_NO_ERROR      0x00
#define MSD_IN_IDLE_STATE          0x01
#define MSD_ERASE_RESET            0x02
#define MSD_ILLEGAL_COMMAND        0x04
#define MSD_COM_CRC_ERROR          0x08
#define MSD_ERASE_SEQUENCE_ERROR   0x10
#define MSD_ADDRESS_ERROR          0x20
#define MSD_PARAMETER_ERROR        0x40
#define MSD_RESPONSE_FAILURE       0xFF

#define SDCARD_BLOCK_SIZE (512)
/****************************************************************************************************************/

#define SPI0_CS_PORT	GPIOA

#define SPI0_PIN_CS		GPIO_PIN_15

#define SET_SDCARD_CS gpio_bit_set(SPI0_CS_PORT, SPI0_PIN_CS)
#define CLR_SDCARD_CS gpio_bit_reset(SPI0_CS_PORT, SPI0_PIN_CS)

void sdcard_disselect(void);
unsigned char sdcard_wait_ready(void);
unsigned char sdcard_select(void);
unsigned char sdcard_spi_read_write_byte(unsigned char data);
unsigned char sdcard_send_block(unsigned char *buf, unsigned char cmd);
unsigned char sdcard_send_cmd(unsigned char cmd, unsigned int arg, unsigned char crc);
void sdcard_spi_init(void);
unsigned char SD_Initialize(void);

unsigned char sdcard_get_response(unsigned char response);
unsigned char sdcard_receive_data(unsigned char *buf, unsigned short len);
unsigned char sdcard_get_csd(unsigned char *csd_data);
unsigned int sdcard_get_sector_count(void);
unsigned char sdcard_get_cid(unsigned char *cid_data);

unsigned char sdcard_read_disk(unsigned char *buf, unsigned int sector, unsigned char cnt);
unsigned char sdcard_write_disk(unsigned char *buf, unsigned int sector, unsigned char cnt);

#endif
