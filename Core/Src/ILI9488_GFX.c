#include "ILI9488_STM32_Driver.h"
#include "ILI9488_GFX.h"

/* Imprecise small delay */
__STATIC_INLINE void DelayUs(volatile uint32_t us)
{
	us *= (SystemCoreClock / 1000000);
	while (us--);
}

void ILI9488_DrawHollowCircle(uint16_t X, uint16_t Y, uint16_t radius, uint16_t color)
{
	int x = radius - 1;
	int y = 0;
	int dx = 1;
	int dy = 1;
	int err = dx - (radius << 1);

	while (x >= y)
	{
		ILI9488_DrawPixel(X + x, Y + y, color);
		ILI9488_DrawPixel(X + y, Y + x, color);
		ILI9488_DrawPixel(X - y, Y + x, color);
		ILI9488_DrawPixel(X - x, Y + y, color);
		ILI9488_DrawPixel(X - x, Y - y, color);
		ILI9488_DrawPixel(X - y, Y - x, color);
		ILI9488_DrawPixel(X + y, Y - x, color);
		ILI9488_DrawPixel(X + x, Y - y, color);

		if (err <= 0)
		{
			y++;
			err += dy;
			dy += 2;
		}

		if (err > 0)
		{
			x--;
			dx += 2;
			err += (-radius << 1) + dx;
		}
	}
}

void ILI9488_DrawFilledCircle(uint16_t X, uint16_t Y, uint16_t radius, uint16_t color)
{
	int x = radius;
	int y = 0;
	int xChange = 1 - (radius << 1);
	int yChange = 0;
	int radiusError = 0;

	while (x >= y)
	{
		for (int i = X - x; i <= X + x; i++)
		{
			ILI9488_DrawPixel(i, Y + y, color);
			ILI9488_DrawPixel(i, Y - y, color);
		}

		for (int i = X - y; i <= X + y; i++)
		{
			ILI9488_DrawPixel(i, Y + x, color);
			ILI9488_DrawPixel(i, Y - x, color);
		}

		y++;
		radiusError += yChange;
		yChange += 2;

		if (((radiusError << 1) + xChange) > 0)
		{
			x--;
			radiusError += xChange;
			xChange += 2;
		}
	}
}

void ILI9488_DrawHollowRectangleCoord(uint16_t X0, uint16_t Y0, uint16_t X1, uint16_t Y1, uint16_t color)
{
	uint16_t xLen = 0;
	uint16_t yLen = 0;
	uint8_t negX = 0;
	uint8_t negY = 0;
	float negCalc = 0;

	negCalc = X1 - X0;
	if(negCalc < 0) negX = 1;
	negCalc = 0;

	negCalc = Y1 - Y0;
	if(negCalc < 0) negY = 1;

	// DRAW HORIZONTAL
	if(!negX)
	{
		xLen = X1 - X0;
	}
	else
	{
		xLen = X0 - X1;
	}
	ILI9488_DrawHLine(X0, Y0, xLen, color);
	ILI9488_DrawHLine(X0, Y1, xLen, color);

	// DRAW VERTICAL
	if(!negY)
	{
		yLen = Y1 - Y0;
	}
	else
	{
		yLen = Y0 - Y1;
	}

	ILI9488_DrawVLine(X0, Y0, yLen, color);
	ILI9488_DrawVLine(X1, Y0, yLen, color);

	if((xLen > 0) || (yLen > 0))
	{
		ILI9488_DrawPixel(X1, Y1, color);
	}
}

void ILI9488_DrawFilledRectangleCoord(uint16_t X0, uint16_t Y0, uint16_t X1, uint16_t Y1, uint16_t color)
{
	uint16_t xLen = 0;
	uint16_t yLen = 0;
	uint8_t negX = 0;
	uint8_t negY = 0;
	int32_t negCalc = 0;
	uint16_t X0True = 0;
	uint16_t Y0True = 0;

	negCalc = X1 - X0;
	if(negCalc < 0) negX = 1;
	negCalc = 0;

	negCalc = Y1 - Y0;
	if(negCalc < 0) negY = 1;

	if(!negX)
	{
		xLen = X1 - X0;
		X0True = X0;
	}
	else
	{
		xLen = X0 - X1;
		X0True = X1;
	}

	if(!negY)
	{
		yLen = Y1 - Y0;
		Y0True = Y0;
	}
	else
	{
		yLen = Y0 - Y1;
		Y0True = Y1;
	}

	ILI9488_DrawRectangle(X0True, Y0True, xLen, yLen, color);
}

void ILI9488_DrawChar(char ch, const uint8_t font[], uint16_t X, uint16_t Y, uint16_t color, uint16_t bgcolor)
{
	if ((ch < 31) || (ch > 127)) return;

	uint8_t fOffset, fWidth, fHeight, fBPL;
	uint8_t *tempChar;

	fOffset = font[0];
	fWidth = font[1];
	fHeight = font[2];
	fBPL = font[3];

	tempChar = (uint8_t*)&font[((ch - 0x20) * fOffset) + 4];

	/* Clear background first */
	ILI9488_DrawRectangle(X, Y, fWidth, fHeight, bgcolor);

	for (int j = 0; j < fHeight; j++)
	{
		for (int i = 0; i < fWidth; i++)
		{
			uint8_t z = tempChar[fBPL * i + ((j & 0xF8) >> 3) + 1];
			uint8_t b = 1 << (j & 0x07);
			if ((z & b) != 0x00)
			{
				ILI9488_DrawPixel(X + i, Y + j, color);
			}
		}
	}
}

void ILI9488_DrawText(const char* str, const uint8_t font[], uint16_t X, uint16_t Y, uint16_t color, uint16_t bgcolor)
{
	uint8_t charWidth;
	uint8_t fOffset = font[0];
	uint8_t fWidth = font[1];

	while (*str)
	{
		ILI9488_DrawChar(*str, font, X, Y, color, bgcolor);

		/* Check character width and calculate proper position */
		uint8_t *tempChar = (uint8_t*)&font[((*str - 0x20) * fOffset) + 4];
		charWidth = tempChar[0];

		if(charWidth + 2 < fWidth)
		{
			X += (charWidth + 2);
		}
		else
		{
			X += fWidth;
		}

		str++;
	}
}

void ILI9488_DrawImage(const uint8_t* image, uint8_t orientation)
{
	if(orientation == SCREEN_HORIZONTAL_1)
	{
		ILI9488_SetRotation(SCREEN_HORIZONTAL_1);
		ILI9488_SetAddress(0, 0, ILI9488_SCREEN_WIDTH - 1, ILI9488_SCREEN_HEIGHT - 1);
	}
	else if(orientation == SCREEN_HORIZONTAL_2)
	{
		ILI9488_SetRotation(SCREEN_HORIZONTAL_2);
		ILI9488_SetAddress(0, 0, ILI9488_SCREEN_WIDTH - 1, ILI9488_SCREEN_HEIGHT - 1);
	}
	else if(orientation == SCREEN_VERTICAL_2)
	{
		ILI9488_SetRotation(SCREEN_VERTICAL_2);
		ILI9488_SetAddress(0, 0, ILI9488_SCREEN_HEIGHT - 1, ILI9488_SCREEN_WIDTH - 1);
	}
	else if(orientation == SCREEN_VERTICAL_1)
	{
		ILI9488_SetRotation(SCREEN_VERTICAL_1);
		ILI9488_SetAddress(0, 0, ILI9488_SCREEN_HEIGHT - 1, ILI9488_SCREEN_WIDTH - 1);
	}

	uint32_t counter = 0;
	for(uint32_t i = 0; i < ILI9488_SCREEN_WIDTH * ILI9488_SCREEN_HEIGHT * 2 / BURST_MAX_SIZE; i++)
	{
		ILI9488_WriteBuffer((uint8_t*)(image + counter), BURST_MAX_SIZE);
		counter += BURST_MAX_SIZE;
		DelayUs(1);
	}
}