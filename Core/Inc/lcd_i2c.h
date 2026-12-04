#ifndef LCD_I2C_H
#define LCD_I2C_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

/* Ð?a ch? I2C m?c d?nh c?a module PCF8574 (A0=A1=A2=1) */
#define LCD_I2C_ADDR   (0x27 << 1)

/* Khai báo hàm public */
void LCD_Init   (I2C_HandleTypeDef *hi2c);
void LCD_Clear  (void);
void LCD_SetCursor(uint8_t row, uint8_t col);
void LCD_Print  (char *str);
void LCD_PrintChar(char c);

#endif /* LCD_I2C_H */
