/**
 ******************************************************************************
 * @file    bargraph.h
 * @brief   Biblioteca de bargraph vertical para display ILI9488
 * @author  Seu Nome
 * @date    2024
 ******************************************************************************
 */

#ifndef BARGRAPH_H
#define BARGRAPH_H

/* Includes ------------------------------------------------------------------*/
#include "stdint.h"
#include "ILI9488_STM32_Driver.h"
#include "ILI9488_GFX.h"

/* Exported defines ----------------------------------------------------------*/
/* Configurações do Bargraph - Personalize aqui */
#define BARGRAPH_X          350      // Posição X (pixels da esquerda)
#define BARGRAPH_Y          30      // Posição Y (pixels do topo)
#define BARGRAPH_WIDTH      70      // Largura da barra
#define BARGRAPH_HEIGHT     250     // Altura total da barra
#define BARGRAPH_BORDER     4       // Espessura da borda

/* Cores do Bargraph */
#define BARGRAPH_COR_FUNDO          BLACK
#define BARGRAPH_COR_BORDA          BLACK
#define BARGRAPH_COR_ZONA_VERDE     GREEN
#define BARGRAPH_COR_ZONA_VERMELHA  RED
#define BARGRAPH_COR_VAZIO          DARKGREY
#define BARGRAPH_COR_DIVISAO        YELLOW

/* Porcentagens das zonas */
#define BARGRAPH_ZONA_VERDE_PERCENT     70  // 70% verde
#define BARGRAPH_ZONA_VERMELHA_PERCENT  30  // 30% vermelho

/* Exported types ------------------------------------------------------------*/
/**
 * @brief Estrutura de configuração do Bargraph
 */
typedef struct {
    uint16_t x;             // Posição X
    uint16_t y;             // Posição Y
    uint16_t largura;       // Largura
    uint16_t altura;        // Altura
    uint16_t borda;         // Espessura da borda
    uint8_t zona_verde_percent;   // Porcentagem da zona verde (0-100)
} Bargraph_Config_t;

/* Exported functions --------------------------------------------------------*/

/**
 * @brief Inicializa o bargraph com configurações padrão
 * @note Chamar UMA VEZ no início do programa
 * @retval None
 */

void Bargraph_Init(void);

/**
 * @brief Inicializa o bargraph com configurações personalizadas
 * @param config: Ponteiro para estrutura de configuração
 * @retval None
 */
void Bargraph_Init_Custom(Bargraph_Config_t *config);

/**
 * @brief Atualiza o bargraph com novo valor do ADC
 * @param adc_value: Valor lido do ADC (0 a 4095)
 * @note Chamar sempre que ler o ADC
 * @retval None
 */
void Bargraph_Update(uint16_t adc_value);

/**
 * @brief Atualiza bargraph e exibe valor numérico abaixo
 * @param adc_value: Valor do ADC (0 a 4095)
 * @param show_percentage: 1 = mostra %, 0 = mostra valor bruto
 * @retval None
 */
void Bargraph_Update_With_Text(uint16_t adc_value, uint8_t show_percentage);

/**
 * @brief Atualiza bargraph apenas se houve mudança significativa (economia de processamento)
 * @param adc_value: Valor do ADC (0 a 4095)
 * @param threshold: Limiar de mudança para redesenhar (recomendado: 40 = ~1%)
 * @retval None
 */
void Bargraph_Update_Smart(uint16_t adc_value, uint16_t threshold);

/**
 * @brief Limpa completamente o bargraph
 * @retval None
 */
void Bargraph_Clear(void);

/**
 * @brief Converte valor ADC para porcentagem
 * @param adc_value: Valor do ADC (0 a 4095)
 * @retval Porcentagem (0 a 100)
 */
uint8_t Bargraph_ADC_To_Percent(uint16_t adc_value);

#endif /* BARGRAPH_H */
