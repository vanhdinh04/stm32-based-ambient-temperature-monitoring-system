#include "lcd_i2c.h"
#include "string.h"

static I2C_HandleTypeDef *_hi2c;
static uint8_t _backlight = 0x08; /* Bit D3 = b?t dèn n?n */

/* G?i 4 byte t?o xung Enable cho LCD (ch? d? 4-bit) */
static void _write4bit(uint8_t nibble, uint8_t rs)
{
    uint8_t data = (nibble & 0xF0) | _backlight | (rs ? 0x01 : 0x00);
    uint8_t buf[4];
    buf[0] = data | 0x04;  /* EN = 1 */
    buf[1] = data;         /* EN = 0 */
    buf[2] = ((nibble << 4) & 0xF0) | _backlight | (rs ? 0x01 : 0x00) | 0x04;
    buf[3] = ((nibble << 4) & 0xF0) | _backlight | (rs ? 0x01 : 0x00);
    HAL_I2C_Master_Transmit(_hi2c, LCD_I2C_ADDR, buf, 4, 10);
    HAL_Delay(2);
}

/* G?i l?nh (RS=0) ho?c d? li?u (RS=1) */
static void _send(uint8_t byte, uint8_t rs)
{
    _write4bit(byte, rs);
}

void LCD_Init(I2C_HandleTypeDef *hi2c)
{
    _hi2c = hi2c;
    HAL_Delay(50);           /* Ch? ngu?n ?n d?nh */
    _send(0x30, 0);          /* Function set: 8-bit mode (l?n 1) */
    HAL_Delay(5);
    _send(0x30, 0);          /* Function set: 8-bit mode (l?n 2) */
    HAL_Delay(1);
    _send(0x30, 0);          /* Function set: 8-bit mode (l?n 3) */
    _send(0x20, 0);          /* Chuy?n sang 4-bit mode */
    _send(0x28, 0);          /* 4-bit, 2 dòng, font 5x8 */
    _send(0x08, 0);          /* T?t màn hình */
    _send(0x01, 0);          /* Xóa màn hình */
    HAL_Delay(2);
    _send(0x06, 0);          /* Entry mode: tang d?a ch?, không d?ch */
    _send(0x0C, 0);          /* B?t màn hình, t?t con tr? */
}

void LCD_Clear(void)
{
    _send(0x01, 0);
    HAL_Delay(2);
}

void LCD_SetCursor(uint8_t row, uint8_t col)
{
    uint8_t addr = (row == 0) ? (0x80 | col) : (0xC0 | col);
    _send(addr, 0);
}

void LCD_PrintChar(char c)  { _send((uint8_t)c, 1); }

void LCD_Print(char *str)
{
    while (*str) LCD_PrintChar(*str++);
}
