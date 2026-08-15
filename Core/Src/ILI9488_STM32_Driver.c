#include "ILI9488_STM32_Driver.h"

volatile uint16_t LCD_HEIGHT = ILI9488_SCREEN_HEIGHT;
volatile uint16_t LCD_WIDTH	 = ILI9488_SCREEN_WIDTH;

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi)
{
	/* Deselect when Tx Complete */
	if(hspi == HSPI_INSTANCE)
	{
		HAL_GPIO_WritePin(LCD_CS_PORT, LCD_CS_PIN, GPIO_PIN_SET);
	}
}

static void ILI9488_SPI_Tx(uint8_t data)
{
	while(!__HAL_SPI_GET_FLAG(HSPI_INSTANCE, SPI_FLAG_TXE));
	HAL_SPI_Transmit(HSPI_INSTANCE, &data, 1, 10);
}

static void ILI9488_SPI_TxBuffer(uint8_t *buffer, uint16_t len)
{
	while(!__HAL_SPI_GET_FLAG(HSPI_INSTANCE, SPI_FLAG_TXE));
	HAL_SPI_Transmit(HSPI_INSTANCE, buffer, len, 100);
}

void ILI9488_WriteCommand(uint8_t cmd)
{
	HAL_GPIO_WritePin(LCD_DC_PORT, LCD_DC_PIN, GPIO_PIN_RESET);	// Command mode
	HAL_GPIO_WritePin(LCD_CS_PORT, LCD_CS_PIN, GPIO_PIN_RESET);	// Select
	ILI9488_SPI_Tx(cmd);
	HAL_GPIO_WritePin(LCD_CS_PORT, LCD_CS_PIN, GPIO_PIN_SET);	// Deselect
}

void ILI9488_WriteData(uint8_t data)
{
	HAL_GPIO_WritePin(LCD_DC_PORT, LCD_DC_PIN, GPIO_PIN_SET);	// Data mode
	HAL_GPIO_WritePin(LCD_CS_PORT, LCD_CS_PIN, GPIO_PIN_RESET);	// Select
	ILI9488_SPI_Tx(data);
	HAL_GPIO_WritePin(LCD_CS_PORT, LCD_CS_PIN, GPIO_PIN_SET);	// Deselect
}

void ILI9488_WriteBuffer(uint8_t *buffer, uint16_t len)
{
	HAL_GPIO_WritePin(LCD_DC_PORT, LCD_DC_PIN, GPIO_PIN_SET);	// Data mode
	HAL_GPIO_WritePin(LCD_CS_PORT, LCD_CS_PIN, GPIO_PIN_RESET);	// Select
	ILI9488_SPI_TxBuffer(buffer, len);
	HAL_GPIO_WritePin(LCD_CS_PORT, LCD_CS_PIN, GPIO_PIN_SET);	// Deselect
}

void ILI9488_SetAddress(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
	uint8_t buffer[4];
	
	// Column Address Set
	buffer[0] = x1 >> 8;
	buffer[1] = x1 & 0xFF;
	buffer[2] = x2 >> 8;
	buffer[3] = x2 & 0xFF;
	ILI9488_WriteCommand(0x2A);
	ILI9488_WriteBuffer(buffer, 4);

	// Page Address Set
	buffer[0] = y1 >> 8;
	buffer[1] = y1 & 0xFF;
	buffer[2] = y2 >> 8;
	buffer[3] = y2 & 0xFF;
	ILI9488_WriteCommand(0x2B);
	ILI9488_WriteBuffer(buffer, 4);

	// Memory Write
	ILI9488_WriteCommand(0x2C);
}

void ILI9488_Reset(void)
{
	HAL_GPIO_WritePin(LCD_RST_PORT, LCD_RST_PIN, GPIO_PIN_RESET);
	HAL_Delay(20);
	HAL_GPIO_WritePin(LCD_RST_PORT, LCD_RST_PIN, GPIO_PIN_SET);
	HAL_Delay(150);
}

void ILI9488_Enable(void)
{
	HAL_GPIO_WritePin(LCD_RST_PORT, LCD_RST_PIN, GPIO_PIN_SET);
}

void ILI9488_Init(void)
{
	ILI9488_Enable();
	ILI9488_Reset();

	// Positive Gamma Control
	ILI9488_WriteCommand(0xE0);
	ILI9488_WriteData(0x00);
	ILI9488_WriteData(0x03);
	ILI9488_WriteData(0x09);
	ILI9488_WriteData(0x08);
	ILI9488_WriteData(0x16);
	ILI9488_WriteData(0x0A);
	ILI9488_WriteData(0x3F);
	ILI9488_WriteData(0x78);
	ILI9488_WriteData(0x4C);
	ILI9488_WriteData(0x09);
	ILI9488_WriteData(0x0A);
	ILI9488_WriteData(0x08);
	ILI9488_WriteData(0x16);
	ILI9488_WriteData(0x1A);
	ILI9488_WriteData(0x0F);

	// Negative Gamma Control
	ILI9488_WriteCommand(0xE1);
	ILI9488_WriteData(0x00);
	ILI9488_WriteData(0x16);
	ILI9488_WriteData(0x19);
	ILI9488_WriteData(0x03);
	ILI9488_WriteData(0x0F);
	ILI9488_WriteData(0x05);
	ILI9488_WriteData(0x32);
	ILI9488_WriteData(0x45);
	ILI9488_WriteData(0x46);
	ILI9488_WriteData(0x04);
	ILI9488_WriteData(0x0E);
	ILI9488_WriteData(0x0D);
	ILI9488_WriteData(0x35);
	ILI9488_WriteData(0x37);
	ILI9488_WriteData(0x0F);

	// Power Control 1
	ILI9488_WriteCommand(0xC0);
	ILI9488_WriteData(0x17);
	ILI9488_WriteData(0x15);

	// Power Control 2
	ILI9488_WriteCommand(0xC1);
	ILI9488_WriteData(0x41);

	// VCOM Control
	ILI9488_WriteCommand(0xC5);
	ILI9488_WriteData(0x00);
	ILI9488_WriteData(0x12);
	ILI9488_WriteData(0x80);

	// Memory Access Control (Rotation)
	ILI9488_WriteCommand(0x36);
	ILI9488_WriteData(0x40);

	// Interface Pixel Format (18-bit)
	ILI9488_WriteCommand(0x3A);
	ILI9488_WriteData(0x66);  // 18-bit color (RGB666)

	// Interface Mode Control
	ILI9488_WriteCommand(0xB0);
	ILI9488_WriteData(0x80);  // SDO NOT USE

	// Frame Rate Control
	ILI9488_WriteCommand(0xB1);
	ILI9488_WriteData(0xA0);

	// Display Inversion Control
	ILI9488_WriteCommand(0xB4);
	ILI9488_WriteData(0x02);

	// Display Function Control
	ILI9488_WriteCommand(0xB6);
	ILI9488_WriteData(0x02);
	ILI9488_WriteData(0x02);
	ILI9488_WriteData(0x3B);

	// Set Image Function
	ILI9488_WriteCommand(0xE9);
	ILI9488_WriteData(0x00);

	// Adjust Control 3
	ILI9488_WriteCommand(0xF7);
	ILI9488_WriteData(0xA9);
	ILI9488_WriteData(0x51);
	ILI9488_WriteData(0x2C);
	ILI9488_WriteData(0x82);

	// Sleep Out
	ILI9488_WriteCommand(0x11);
	HAL_Delay(120);

	// Display ON
	ILI9488_WriteCommand(0x29);
	HAL_Delay(50);

	// Set default rotation
	ILI9488_SetRotation(SCREEN_VERTICAL_1);
}

void ILI9488_SetRotation(uint8_t rotation)
{
	ILI9488_WriteCommand(0x36);
	
	switch(rotation)
	{
	case SCREEN_VERTICAL_1:
		ILI9488_WriteData(0x48);
		LCD_WIDTH = 128;
		LCD_HEIGHT = 160;
		break;
	case SCREEN_HORIZONTAL_1:
		ILI9488_WriteData(0x28);
		LCD_WIDTH  = 160;
		LCD_HEIGHT = 128;
		break;
	case SCREEN_VERTICAL_2:
		ILI9488_WriteData(0x88);
		LCD_WIDTH  = 128;
		LCD_HEIGHT = 160;
		break;
	case SCREEN_HORIZONTAL_2:
		ILI9488_WriteData(0xE8);
		LCD_WIDTH  = 160;
		LCD_HEIGHT = 128;
		break;
	default:
		break;
	}
}

void ILI9488_DrawColor(uint16_t color)
{
    uint8_t r, g, b;
    RGB565_to_RGB666(color, &r, &g, &b);

    uint8_t buffer[3] = {r, g, b};
    ILI9488_WriteBuffer(buffer, 3);
}

void ILI9488_DrawColorBurst(uint16_t color, uint32_t size)
{
    uint8_t r, g, b;
    RGB565_to_RGB666(color, &r, &g, &b);

    HAL_GPIO_WritePin(LCD_DC_PORT, LCD_DC_PIN, GPIO_PIN_SET);  // Data mode
    HAL_GPIO_WritePin(LCD_CS_PORT, LCD_CS_PIN, GPIO_PIN_RESET); // Select

    // Envia pixel por pixel (3 bytes cada)
    for(uint32_t i = 0; i < size; i++)
    {
        uint8_t pixel[3] = {r, g, b};
        HAL_SPI_Transmit(HSPI_INSTANCE, pixel, 3, 100);
    }

    HAL_GPIO_WritePin(LCD_CS_PORT, LCD_CS_PIN, GPIO_PIN_SET);   // Deselect
}

void ILI9488_FillScreen(uint16_t color)
{
	ILI9488_SetAddress(0, 0, LCD_WIDTH - 1, LCD_HEIGHT - 1);
	ILI9488_DrawColorBurst(color, LCD_WIDTH * LCD_HEIGHT);
}

void ILI9488_DrawPixel(uint16_t x, uint16_t y, uint16_t color)
{
	if((x >= LCD_WIDTH) || (y >= LCD_HEIGHT)) return;

	uint8_t r, g, b;
	RGB565_to_RGB666(color, &r, &g, &b);

	ILI9488_SetAddress(x, y, x, y);
	
	uint8_t buffer[3] = {r, g, b};
	ILI9488_WriteBuffer(buffer, 3);
}

void ILI9488_DrawRectangle(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color)
{
	if((x >= LCD_WIDTH) || (y >= LCD_HEIGHT)) return;

	if((x + width - 1) >= LCD_WIDTH)
	{
		width = LCD_WIDTH - x;
	}

	if((y + height - 1) >= LCD_HEIGHT)
	{
		height = LCD_HEIGHT - y;
	}

	ILI9488_SetAddress(x, y, x + width - 1, y + height - 1);
	ILI9488_DrawColorBurst(color, height * width);
}

void ILI9488_DrawHLine(uint16_t x, uint16_t y, uint16_t width, uint16_t color)
{
	if((x >= LCD_WIDTH) || (y >= LCD_HEIGHT)) return;

	if((x + width - 1) >= LCD_WIDTH)
	{
		width = LCD_WIDTH - x;
	}

	ILI9488_SetAddress(x, y, x + width - 1, y);
	ILI9488_DrawColorBurst(color, width);
}

void ILI9488_DrawVLine(uint16_t x, uint16_t y, uint16_t height, uint16_t color)
{
	if((x >= LCD_WIDTH) || (y >= LCD_HEIGHT)) return;

	if((y + height - 1) >= LCD_HEIGHT)
	{
		height = LCD_HEIGHT - y;
	}

	ILI9488_SetAddress(x, y, x, y + height - 1);
	ILI9488_DrawColorBurst(color, height);
}
