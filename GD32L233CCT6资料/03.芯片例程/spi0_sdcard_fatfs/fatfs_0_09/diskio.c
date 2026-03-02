#include "gd32l23x.h" 
#include "ffconf.h" 
#include "diskio.h" 
#include "spi_sdcard.h "
#define SECTOR_SIZE 512U  //定义SD内存卡每扇区大小512字节

/*-----------------------------------------------------------------------*/ 
/* Initialize Disk Drive */ 
/*-----------------------------------------------------------------------*/ 
DSTATUS disk_initialize(BYTE drv) 	/* Physical drive number (0) */  
{ 	
	return 0; 
} 
/*-----------------------------------------------------------------------*/ 
/* Get Disk Status */ 
/*-----------------------------------------------------------------------*/ 

DSTATUS disk_status ( BYTE drv)		/* Physical drive number (0) */  
{ 
	return 0; 
} 
/*-----------------------------------------------------------------------*/ 
/* Read Sector(s) */ 
/*-----------------------------------------------------------------------*/ 
DRESULT disk_read( 
BYTE drv, 					/* Physical drive number (0) */ 
BYTE *buff, 				/* Pointer to the data buffer to store read data */ 
DWORD sector, 				/* Start sector number (LBA) */ 
BYTE count 					/* Sector count (1..255) */ 
) 
{ 
	if(count==1)/* 1个sector的读操作 */            
        sdcard_read_disk(buff,sector,1);//调用SPI底层读数据块函数      
    
    else/* 多个sector的读操作 */  
        sdcard_read_disk(buff,sector,count);//调用SPI底层读多块数据函数
    
    return RES_OK;
} 
/*-----------------------------------------------------------------------*/ 
/* Write Sector(s) */ 
/*-----------------------------------------------------------------------*/ 
#if _READONLY == 0
DRESULT disk_write ( 
BYTE drv, 				/* Physical drive number (0) */ 
const BYTE *buff, 		/* Pointer to the data to be written */ 
DWORD sector, 			/* Start sector number (LBA) */ 
BYTE count 				/* Sector count (1..255) */ 
) 
{ 
	if(count==1)/* 1个sector的写操作 */
        sdcard_write_disk((uint8_t *)(&buff[0]),sector,1);
    else/* 多个sector的写操作 */
        sdcard_write_disk((uint8_t *)(&buff[0]),sector,count);
    return RES_OK;

} 
#endif 				/* _READONLY */
/*-----------------------------------------------------------------------*/ 
/* Get current time */ 
/*-----------------------------------------------------------------------*/ 
DWORD get_fattime () 
{ 
	return 0;
} 
/*-----------------------------------------------------------------------*/ 
/* Miscellaneous Functions */ 
/*-----------------------------------------------------------------------*/ 
DRESULT disk_ioctl ( 
BYTE drv, 				// Physical drive number (0) 
BYTE ctrl, 				// Control code 
void *buff 				// Buffer to send/receive control data 
) 
{ 
 	return RES_OK;
} 
