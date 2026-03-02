#ifndef __OLED_H_
#define __OLED_H _

#include <stdint.h>

#define OLED_RCU		RCU_GPIOB
#define OLED_PORT 		GPIOB
#define OLED_SCL_PIN 	GPIO_PIN_11	//PB0	>--<	SCL
#define OLED_SDA_PIN 	GPIO_PIN_12	//PB1	>--<	SDA
#define OLED_RES_PIN	GPIO_PIN_13	//PB2	>--<	RES
#define OLED_DC_PIN		GPIO_PIN_14	//PB3	>--<	DC
#define OLED_CS_PIN		GPIO_PIN_15	//PB4	>--<	CS

#define SET_OLED_SCL	gpio_bit_set(OLED_PORT, OLED_SCL_PIN)
#define CLR_OLED_SCL	gpio_bit_reset(OLED_PORT, OLED_SCL_PIN)

#define SET_OLED_SDA	gpio_bit_set(OLED_PORT, OLED_SDA_PIN)
#define CLR_OLED_SDA	gpio_bit_reset(OLED_PORT, OLED_SDA_PIN)

#define SET_OLED_RES	gpio_bit_set(OLED_PORT, OLED_RES_PIN)
#define CLR_OLED_RES	gpio_bit_reset(OLED_PORT, OLED_RES_PIN)

#define SET_OLED_DC		gpio_bit_set(OLED_PORT, OLED_DC_PIN)
#define CLR_OLED_DC		gpio_bit_reset(OLED_PORT, OLED_DC_PIN)

#define SET_OLED_CS		gpio_bit_set(OLED_PORT, OLED_CS_PIN)
#define CLR_OLED_CS		gpio_bit_reset(OLED_PORT, OLED_CS_PIN)

#define OLED_CMD  0	//Ð´ÃüÁî
#define OLED_DATA 1	//Ð´Êý¾Ý

enum{
	OLED_FONT_SIZE_8 = 8,
	OLED_FONT_SIZE_12 = 12,
	OLED_FONT_SIZE_16 = 16,
	OLED_FONT_SIZE_24 = 24,
	OLED_FONT_SIZE_32 = 32,
	OLED_FONT_SIZE_64 = 64
};

void OLED_IO_Init(void);
void OLED_Init(void);
void OLED_Write_Byte(uint8_t data,uint8_t cmd);
void OLED_Refresh(void);
void OLED_Clear(void);
void OLED_Fill(void);
void OLED_ColorTurn(uint8_t i);
void OLED_DisplayTurn(uint8_t i);
void OLED_DisPlay_On(void);
void OLED_DisPlay_Off(void);

void OLED_DrawPoint(uint8_t x,uint8_t y,uint8_t t);
void OLED_DrawPoint_Refresh(uint8_t x,uint8_t y,uint8_t t);

void OLED_DrawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t mode);
void OLED_DrawLine_Refresh(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t mode);

void OLED_DrawCircle(uint8_t x, uint8_t y, uint8_t radius);
void OLED_DrawCircle_Refresh(uint8_t x, uint8_t y, uint8_t radius);

void OLED_ShowChar(uint8_t x, uint8_t y, uint8_t chr, uint8_t size1, uint8_t mode);
void OLED_ShowChar_Refresh(uint8_t x, uint8_t y, uint8_t chr, uint8_t size1, uint8_t mode);

void OLED_ShowString(uint8_t x, uint8_t y, uint8_t *chr, uint8_t size1, uint8_t mode);
void OLED_ShowString_Refresh(uint8_t x, uint8_t y, uint8_t *chr, uint8_t size1, uint8_t mode);

void OLED_ShowChinese(uint8_t x, uint8_t y, uint8_t num, uint8_t size1, uint8_t mode);
void OLED_ShowChinese_Refresh(uint8_t x, uint8_t y, uint8_t num, uint8_t size1, uint8_t mode);

void OLED_ShowPicture(uint8_t x, uint8_t y, uint8_t sizex, uint8_t sizey, uint8_t BMP[], uint8_t mode);
void OLED_ShowPicture_Refresh(uint8_t x, uint8_t y, uint8_t sizex, uint8_t sizey, uint8_t BMP[], uint8_t mode);

#endif
