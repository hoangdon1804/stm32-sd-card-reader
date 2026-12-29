/* Driver ILI9341 qua SPI5 (PF7=SCK, PF9=MOSI, PC2=CS, PD13=D/C, PD12=RD) */
#include "lcd.h"
#include "font5x7.h"

extern SPI_HandleTypeDef hspi5;

static uint8_t s_buf[480];

static void Cmd(uint8_t c)
{
  HAL_GPIO_WritePin(LCD_DC_GPIO_Port, LCD_DC_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_RESET);
  HAL_SPI_Transmit(&hspi5, &c, 1, 10);
  HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_SET);
}

static void Data(const uint8_t *d, uint16_t n)
{
  HAL_GPIO_WritePin(LCD_DC_GPIO_Port, LCD_DC_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_RESET);
  HAL_SPI_Transmit(&hspi5, (uint8_t *)d, n, 100);
  HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_SET);
}

static void Data8(uint8_t v) { Data(&v, 1); }

static void Window(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
  uint16_t x2 = x + w - 1U, y2 = y + h - 1U;
  uint8_t  c[4] = { x >> 8, x & 0xFF, x2 >> 8, x2 & 0xFF };
  uint8_t  p[4] = { y >> 8, y & 0xFF, y2 >> 8, y2 & 0xFF };
  Cmd(0x2A); Data(c, 4);
  Cmd(0x2B); Data(p, 4);
  Cmd(0x2C);
}

void LCD_Init(void)
{
  /* SPI5 dung chung voi cam bien gyro: phai bo chon gyro (PC1 = 1) */
  HAL_GPIO_WritePin(GYRO_CS_GPIO_Port, GYRO_CS_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(LCD_RD_GPIO_Port,  LCD_RD_Pin,  GPIO_PIN_SET);
  HAL_GPIO_WritePin(LCD_CS_GPIO_Port,  LCD_CS_Pin,  GPIO_PIN_SET);

  Cmd(0x01); HAL_Delay(120);        /* software reset                      */
  Cmd(0x3A); Data8(0x55);           /* 16 bit/pixel RGB565                 */
  Cmd(0x36); Data8(0x48);           /* huong man hinh; nguoc thi doi 0x88  */
  Cmd(0x11); HAL_Delay(120);        /* sleep out                           */
  LCD_Fill(0, 0, LCD_W, LCD_H, C_BLACK);
  Cmd(0x29);                        /* display on                          */
}

void LCD_Fill(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
  uint32_t left = (uint32_t)w * h * 2U, i, n;

  if (left == 0U) { return; }
  for (i = 0; i < sizeof(s_buf); i += 2U) {
    s_buf[i] = color >> 8;
    s_buf[i + 1U] = color & 0xFF;
  }
  Window(x, y, w, h);
  while (left) {
    n = (left > sizeof(s_buf)) ? sizeof(s_buf) : left;
    Data(s_buf, (uint16_t)n);
    left -= n;
  }
}

static void PutChar(uint16_t x, uint16_t y, char ch, uint16_t fg, uint16_t bg)
{
  uint8_t  row, col, bits;
  uint16_t color, i = 0;

  if (ch < 32 || ch > 126) { ch = '?'; }
  for (row = 0; row < 16; row++) {
    for (col = 0; col < 12; col++) {
      bits  = (col < 10) ? font5x7[ch - 32][col / 2] : 0;
      color = ((bits >> (row / 2)) & 1U) ? fg : bg;
      s_buf[i++] = color >> 8;
      s_buf[i++] = color & 0xFF;
    }
  }
  Window(x, y, 12, 16);
  Data(s_buf, i);                   /* 12*16*2 = 384 byte */
}

void LCD_Text(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg)
{
  while (*s && x + 12U <= LCD_W) { PutChar(x, y, *s++, fg, bg); x += 12U; }
}
