#ifndef ILI9488_STM32_DRIVER_H
#define ILI9488_STM32_DRIVER_H

#include "stm32l4xx_hal.h"

extern SPI_HandleTypeDef hspi1;

#define ILI9488_SCREEN_HEIGHT 	128
#define ILI9488_SCREEN_WIDTH 	160

/* PIN Configuration - Adapte conforme sua conexão */
#define HSPI_INSTANCE			&hspi1
#define LCD_CS_PORT				GPIOB
#define LCD_CS_PIN				GPIO_PIN_4
#define LCD_DC_PORT				GPIOB
#define LCD_DC_PIN				GPIO_PIN_5
#define	LCD_RST_PORT			GPIOB
#define	LCD_RST_PIN				GPIO_PIN_6

#define BURST_MAX_SIZE 			500

/* Color Definitions (RGB565 format for compatibility) */
#define BLACK      				0x0000
#define NAVY        			0x000F
#define DARKGREEN   			0x03E0
#define DARKCYAN    			0x03EF
#define MAROON      			0x7800
#define PURPLE      			0x780F
#define OLIVE       			0x7BE0
#define LIGHTGREY   			0xC618
#define DARKGREY    			0x7BEF
#define BLUE        			0x001F
#define GREEN       			0x07E0
#define CYAN        			0x07FF
#define RED         			0xF800
#define MAGENTA     			0xF81F
#define YELLOW      			0xFFE0
#define WHITE       			0xFFFF
#define ORANGE      			0xFD20
#define GREENYELLOW 			0xAFE5
#define PINK        			0xF81F

/* Screen Orientation */
#define SCREEN_VERTICAL_1		0
#define SCREEN_HORIZONTAL_1		1
#define SCREEN_VERTICAL_2		2
#define SCREEN_HORIZONTAL_2		3

/* Function Prototypes */
void ILI9488_WriteCommand(uint8_t cmd);
void ILI9488_WriteData(uint8_t data);
void ILI9488_WriteBuffer(uint8_t *buffer, uint16_t len);
void ILI9488_Reset(void);
void ILI9488_Enable(void);
void ILI9488_Init(void);
void ILI9488_SetRotation(uint8_t rotation);
void ILI9488_SetAddress(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);
void ILI9488_DrawColor(uint16_t color);
void ILI9488_DrawColorBurst(uint16_t color, uint32_t size);
void ILI9488_FillScreen(uint16_t color);
void ILI9488_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void ILI9488_DrawRectangle(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color);
void ILI9488_DrawHLine(uint16_t x, uint16_t y, uint16_t width, uint16_t color);
void ILI9488_DrawVLine(uint16_t x, uint16_t y, uint16_t height, uint16_t color);

/* Helper function to convert RGB565 to RGB666 */
// VERSÃO CORRIGIDA (copie isto)
static inline void RGB565_to_RGB666(uint16_t color, uint8_t *r, uint8_t *g, uint8_t *b)
{
    // Red (5 bits → 8 bits)
    uint8_t r5 = (color >> 11) & 0x1F;
    *r = (r5 << 3) | (r5 >> 2);

    // Green (6 bits → 8 bits)
    uint8_t g6 = (color >> 5) & 0x3F;
    *g = (g6 << 2) | (g6 >> 4);

    // Blue (5 bits → 8 bits)
    uint8_t b5 = color & 0x1F;
    *b = (b5 << 3) | (b5 >> 2);
}
#endif
