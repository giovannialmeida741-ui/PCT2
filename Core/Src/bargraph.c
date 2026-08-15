/**
 ******************************************************************************
 * @file    bargraph.c
 * @brief   Implementação da biblioteca de bargraph vertical
 ******************************************************************************
 */

/* Includes ------------------------------------------------------------------*/
#include "bargraph.h"
#include "fonts.h"
#include <stdio.h>
#include <stdlib.h>

/* Private defines -----------------------------------------------------------*/
#define ALTURA_ZONA_VERDE   ((BARGRAPH_HEIGHT * BARGRAPH_ZONA_VERDE_PERCENT) / 100)
#define ALTURA_ZONA_VERMELHA (BARGRAPH_HEIGHT - ALTURA_ZONA_VERDE)
#define Y_INICIO_VERDE      (BARGRAPH_Y + BARGRAPH_HEIGHT - ALTURA_ZONA_VERDE)
#define Y_INICIO_VERMELHO   BARGRAPH_Y

/* Private variables ---------------------------------------------------------*/
static uint16_t ultimo_adc_value = 0xFFFF;  // Para função Smart

/* Private function prototypes -----------------------------------------------*/
static void Bargraph_Draw_Frame(void);
static void Bargraph_Draw_Fill(uint16_t altura_pixels);

/* Public functions ----------------------------------------------------------*/

/**
 * @brief Inicializa o bargraph com configurações padrão
 */
void Bargraph_Init(void)
{
    /* Limpa área do bargraph */
    ILI9488_DrawFilledRectangleCoord(
        BARGRAPH_X - BARGRAPH_BORDER - 5,
        BARGRAPH_Y - BARGRAPH_BORDER - 5,
        BARGRAPH_X + BARGRAPH_WIDTH + BARGRAPH_BORDER + 5,
        BARGRAPH_Y + BARGRAPH_HEIGHT + BARGRAPH_BORDER + 5,
        BARGRAPH_COR_FUNDO
    );
    
    /* Desenha moldura e divisões */
    Bargraph_Draw_Frame();
    
    /* Preenche área interna com cor vazia */
    ILI9488_DrawRectangle(
        BARGRAPH_X,
        BARGRAPH_Y,
        BARGRAPH_WIDTH,
        BARGRAPH_HEIGHT,
        BARGRAPH_COR_VAZIO
    );
    
    /* Labels opcionais */
    ILI9488_DrawText("MAX", FONT2, BARGRAPH_X - BARGRAPH_WIDTH + 15, BARGRAPH_Y, WHITE, BARGRAPH_COR_FUNDO);
    
    char label_zona[40];
    sprintf(label_zona, "Sobretensao");
    ILI9488_DrawText(label_zona, FONT2, BARGRAPH_X - BARGRAPH_WIDTH - 5, Y_INICIO_VERDE - 5, BARGRAPH_COR_DIVISAO, BARGRAPH_COR_FUNDO);
    
    ILI9488_DrawText("MIN", FONT2, BARGRAPH_X - BARGRAPH_WIDTH + 15, BARGRAPH_Y + BARGRAPH_HEIGHT - 10, WHITE, BARGRAPH_COR_FUNDO);
}

/**
 * @brief Inicializa bargraph com configurações personalizadas
 */
void Bargraph_Init_Custom(Bargraph_Config_t *config)
{
    // TODO: Implementar versão customizável
    // Por enquanto, usa a padrão
}

/**
 * @brief Atualiza o bargraph com novo valor do ADC
 */
void Bargraph_Update(uint16_t adc_value)
{
    /* Limita valor entre 0 e 4095 */
    if(adc_value > 4095) adc_value = 4095;
    
    /* Calcula altura do preenchimento em pixels (0 a BARGRAPH_HEIGHT) */
    uint16_t altura_preenchida = (adc_value * BARGRAPH_HEIGHT) / 4095;
    
    /* Limpa toda a área (vazio) */
    ILI9488_DrawRectangle(
        BARGRAPH_X,
        BARGRAPH_Y,
        BARGRAPH_WIDTH,
        BARGRAPH_HEIGHT,
        BARGRAPH_COR_VAZIO
    );
    
    /* Desenha preenchimento */
    Bargraph_Draw_Fill(altura_preenchida);
    
    /* Redesenha linha divisória */
    ILI9488_DrawHLine(
        BARGRAPH_X,
        Y_INICIO_VERDE,
        BARGRAPH_WIDTH,
        BARGRAPH_COR_DIVISAO
    );
}

/**
 * @brief Atualiza bargraph e exibe valor numérico
 */
void Bargraph_Update_With_Text(uint16_t adc_value, uint8_t show_percentage)
{
    /* Atualiza barra */
    Bargraph_Update(adc_value);
    
    /* Prepara texto */
    char texto[30];
    
    if(show_percentage)
    {
        /* Calcula porcentagem */
        uint16_t porcentagem = Bargraph_ADC_To_Percent(adc_value);
        sprintf(texto, "%d%%   ", porcentagem);
    }
    else
    {
        /* Mostra valor bruto */
        sprintf(texto, "%d    ", adc_value);
    }
    
    /* Limpa área do texto */
    ILI9488_DrawRectangle(
        BARGRAPH_X - 30,
        BARGRAPH_Y + BARGRAPH_HEIGHT + 20,
        150,
        25,
        BARGRAPH_COR_FUNDO
    );
    
    /* Exibe texto */
    ILI9488_DrawText(texto, FONT4, BARGRAPH_X, BARGRAPH_Y + BARGRAPH_HEIGHT + 20, CYAN, BARGRAPH_COR_FUNDO);
}

/**
 * @brief Atualiza apenas se houver mudança significativa
 */
void Bargraph_Update_Smart(uint16_t adc_value, uint16_t threshold)
{
    /* Verifica se mudou significativamente */
    if(abs(adc_value - ultimo_adc_value) > threshold)
    {
        Bargraph_Update(adc_value);
        ultimo_adc_value = adc_value;
    }
}

/**
 * @brief Limpa o bargraph
 */
void Bargraph_Clear(void)
{
    ILI9488_DrawFilledRectangleCoord(
        BARGRAPH_X - BARGRAPH_BORDER - 5,
        BARGRAPH_Y - BARGRAPH_BORDER - 5,
        BARGRAPH_X + BARGRAPH_WIDTH + BARGRAPH_BORDER + 60,
        BARGRAPH_Y + BARGRAPH_HEIGHT + BARGRAPH_BORDER + 350,
        BARGRAPH_COR_FUNDO
    );
    
    ultimo_adc_value = 0xFFFF;
}

/**
 * @brief Converte ADC para porcentagem
 */
uint8_t Bargraph_ADC_To_Percent(uint16_t adc_value)
{
    return (adc_value * 100) / 4095;
}

/* Private functions ---------------------------------------------------------*/

/**
 * @brief Desenha a moldura do bargraph
 */
static void Bargraph_Draw_Frame(void)
{
    /* Borda externa */
    ILI9488_DrawHollowRectangleCoord(
        BARGRAPH_X - BARGRAPH_BORDER,
        BARGRAPH_Y - BARGRAPH_BORDER,
        BARGRAPH_X + BARGRAPH_WIDTH + BARGRAPH_BORDER,
        BARGRAPH_Y + BARGRAPH_HEIGHT + BARGRAPH_BORDER,
        BARGRAPH_COR_BORDA
    );
    
    /* Linha divisória entre zonas */
    ILI9488_DrawHLine(
        BARGRAPH_X - BARGRAPH_BORDER - 10,
        Y_INICIO_VERDE,
        BARGRAPH_WIDTH + (BARGRAPH_BORDER * 2) + 20,
        BARGRAPH_COR_DIVISAO
    );
}

/**
 * @brief Desenha o preenchimento do bargraph
 */
static void Bargraph_Draw_Fill(uint16_t altura_preenchida)
{
    if(altura_preenchida == 0) return;
    
    /* Calcula Y inicial do preenchimento (de baixo para cima) */
    uint16_t y_preenchimento = BARGRAPH_Y + BARGRAPH_HEIGHT - altura_preenchida;
    
    /* Verifica se entra na zona verde */
    if(altura_preenchida <= ALTURA_ZONA_VERDE)
    {
        /* CASO 1: Totalmente na zona verde (0% a 70%) */
        ILI9488_DrawRectangle(
            BARGRAPH_X,
            y_preenchimento,
            BARGRAPH_WIDTH,
            altura_preenchida,
            BARGRAPH_COR_ZONA_VERDE
        );
    }
    else
    {
        /* CASO 2: Entra na zona vermelha (70% a 100%) */
        
        /* 2.1 - Preenche zona verde completa */
        ILI9488_DrawRectangle(
            BARGRAPH_X,
            Y_INICIO_VERDE,
            BARGRAPH_WIDTH,
            ALTURA_ZONA_VERDE,
            BARGRAPH_COR_ZONA_VERDE
        );
        
        /* 2.2 - Preenche zona vermelha (parcial ou total) */
        uint16_t altura_vermelha = altura_preenchida - ALTURA_ZONA_VERDE;
        uint16_t y_vermelho = BARGRAPH_Y + BARGRAPH_HEIGHT - altura_preenchida;
        
        ILI9488_DrawRectangle(
            BARGRAPH_X,
            y_vermelho,
            BARGRAPH_WIDTH,
            altura_vermelha,
            BARGRAPH_COR_ZONA_VERMELHA
        );
    }
}

