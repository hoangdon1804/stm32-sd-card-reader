#ifndef LCD_DRIVER_H
#define LCD_DRIVER_H

#include "main.h"

#define LCD_W 240U
#define LCD_H 320U

#define RGB565(r,g,b) (uint16_t)((((r) & 0xF8U) << 8) | (((g) & 0xFCU) << 3) | ((b) >> 3))
#define C_BLACK  RGB565(0,0,0)
#define C_WHITE  RGB565(255,255,255)
#define C_GRAY   RGB565(70,70,80)
#define C_BLUE   RGB565(20,70,160)
#define C_GREEN  RGB565(40,200,90)
#define C_RED    RGB565(230,60,50)
#define C_YELLOW RGB565(250,200,40)
#define C_CYAN   RGB565(90,210,240)

void LCD_Init(void);
void LCD_Fill(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
/* Ky tu 5x7 phong to 2 lan: moi o rong 12, cao 16 pixel -> 20 ky tu/dong */
void LCD_Text(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg);

#endif
