#ifndef __SSD1306_H__
#define __SSD1306_H__

#include "stm32f4xx_hal.h"
#include "ssd1306_conf.h"
#include "fonts.h"

typedef enum {
    Black = 0x00,
    White = 0x01
} SSD1306_Color;

void ssd1306_Init(void);
void ssd1306_UpdateScreen(void);
void ssd1306_Fill(SSD1306_Color color);

void ssd1306_DrawPixel(uint8_t x, uint8_t y, SSD1306_Color color);
void ssd1306_SetCursor(uint8_t x, uint8_t y);

void ssd1306_WriteChar(char ch, SSD1306_Color color);
void ssd1306_WriteString(const char* str, SSD1306_Color color);

#endif