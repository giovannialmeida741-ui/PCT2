/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ILI9488_GFX.h"
#include "ILI9488_STM32_Driver.h"
#include "fonts.h"
#include <stdio.h>
#include <string.h>
#include "bargraph.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

SPI_HandleTypeDef hspi1;

TIM_HandleTypeDef htim2;
TIM_HandleTypeDef htim7;

/* USER CODE BEGIN PV */
uint16_t adc_data;
volatile uint32_t contador = 0;
volatile uint32_t resultado = 0;
volatile int8_t sinal = 1;
char buffer_anterior[40] = "";


// Flag para sinalizar quando calcular
volatile uint8_t flag_calcular = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI1_Init(void);
static void MX_TIM2_Init(void);
static void MX_ADC1_Init(void);
static void MX_TIM7_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void Desativar_PonteH()
{
	HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_1);  //TRAVO OS 2 PWMS EM NIVEL BAIXO, MUDEI ELES PARA FICAREM DESLIGADOS NO CUBEMX
	HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_2);

	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET); //EM SET O MOSFET P DESLIGA
	//NAO TENHO CONTROLE DO PINO DE CONTROLE KK, MAS MESMO COM ELE LIGADO, SE OS OUTROS 3 ESTIVEREM FECHADOS NÃO TEM CURTO

}

void Horario()
{ //aqui vamos ligar uma diagonal, vamos assumir que o pino de controle nessa configuração esta settado, então temos que resetar o pino MOSFET P, e desligar um dos pwms, enquanto liberamos o outro.
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET); //EM SET O MOSFET P DESLIGA
	HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_1); //desliguei pwm1

	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2); //LIGUEI PWM2, so ligo a diagonal depois de desligar a outra

}

void AntiHorario()
{//supor que aqui controle esta em 0
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET); //LIGO mosfet p
	HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_2); //desliguei pwm2

	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1); //LIGUEI PWM1
}

void LePotenciometro()
{//essa função le o potenciometro e joga para os 2 pwms ao msm tempo
	HAL_ADC_Start(&hadc1);
	HAL_ADC_PollForConversion(&hadc1, 100);
	adc_data = HAL_ADC_GetValue(&hadc1);
	__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, adc_data * 1999 / 4095);
	__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, adc_data * 1999 / 4095);
	HAL_Delay(20); //para não ler o tempo t0do, essa função vai ser chaamada no loop
}
int8_t Ler_Sinal_Com_Debouncing(void)
{
    // Faz 3 leituras com pequeno delay entre elas
    GPIO_PinState leitura1 = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_2);
    HAL_Delay(5);
    GPIO_PinState leitura2 = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_2);
    HAL_Delay(5);
    GPIO_PinState leitura3 = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_2);

    // Só retorna o novo valor se as 3 leituras forem iguais
    if(leitura1 == leitura2 && leitura2 == leitura3)
    {
        if(leitura1 == GPIO_PIN_RESET)  // Pino em LOW (0V)
        {
            return 1;   // POSITIVO (Horário)
        }
        else  // Pino em HIGH (3.3V)
        {
            return -1;  // NEGATIVO (Anti-Horário)
        }
    }

    // Se as leituras não foram consistentes, mantém o sinal atual
    return sinal;
}

void Controlar_PonteH_Seguro(void)
{
    static int8_t sinal_anterior = 0;  // Inicializa com valor neutro
    int8_t novo_sinal;

    // Lê o sinal com debouncing
    novo_sinal = Ler_Sinal_Com_Debouncing();

    // Detecta mudança de sinal
    if(novo_sinal != sinal_anterior)
    {
        // PASSO 1: Desliga a ponte H completamente (SEGURANÇA)
        Desativar_PonteH();
        HAL_Delay(50);  // Tempo de segurança para garantir desligamento

        // PASSO 2: Atualiza o sinal global
        sinal = novo_sinal;
        sinal_anterior = novo_sinal;

        // PASSO 3: Ativa a diagonal correta
        if(sinal > 0)
        {
            Horario();  // Ativa diagonal horária
        }
        else
        {
            AntiHorario();  // Ativa diagonal anti-horária
        }

        HAL_Delay(10);  // Pequeno delay para estabilização
    }

    // PASSO 4: Atualiza PWM continuamente (se ponte estiver ativa)
    if(sinal != 0)
    {
        LePotenciometro();
    }
}

void Atualizar_Direcao_Smart(int8_t sinal)
{
    static int8_t ultimo_sinal = 127;

    if(sinal != ultimo_sinal)
    {
        ILI9488_DrawFilledRectangleCoord(90, 240, 280, 265, BLACK);

        if(sinal > 0)
        {
            ILI9488_DrawText("Horario", FONT4, 90, 240, WHITE, BLACK);
        }
        else
        {
            ILI9488_DrawText("Anti-Horario", FONT4, 90, 240, WHITE, BLACK);
        }

        ultimo_sinal = sinal;
    }
}
void Atualizar_Sinal(void)
{
    GPIO_PinState estado_pino = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_2);

    if(estado_pino == GPIO_PIN_RESET)  // Pino em LOW (0V)
    {
        sinal = 1;   // POSITIVO
    }
    else  // Pino em HIGH (3.3V)
    {
        sinal = -1;  // NEGATIVO
    }
}
void Exibir_Resultado(void)
{
    char buffer[40];
    int32_t valor_com_sinal;

    // Aplica o sinal ao valor
    valor_com_sinal = (int32_t)resultado * sinal;

    // Formata o texto com o sinal
    sprintf(buffer, "   %ld RPM", valor_com_sinal);

    // Só redesenha se mudou (otimização)
    if(strcmp(buffer, buffer_anterior) != 0)
    {
        // LIMPA O FUNDO (TEM Q ARRUMAR)
    	ILI9488_DrawFilledRectangleCoord(160, 140, 200, 220, BLACK);
        // AAAAnha o novo valor
        ILI9488_DrawText(buffer, FONT4, 160, 140, WHITE, BLACK);

        // Salva para comparação
        strcpy(buffer_anterior, buffer);
    }
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI1_Init();
  MX_TIM2_Init();
  MX_ADC1_Init();
  MX_TIM7_Init();
  /* USER CODE BEGIN 2 */

  HAL_TIM_Base_Start_IT(&htim7);

  // Inicializa o display ILI9488

  ILI9488_Init();


  // **ADICIONE ESTA LINHA para mudar para horizontal**
  ILI9488_SetRotation(SCREEN_HORIZONTAL_1);  // Agora é 480x320 (horizontal)

  // Preenche a tela com cor branca
  ILI9488_FillScreen(WHITE);
  HAL_Delay(1000);

  // Preenche a tela com cor preta
  ILI9488_FillScreen(BLACK);
  HAL_Delay(1000);

  // Desenha texto
  ILI9488_DrawText("PCT MILEAGE - SE - 2025/2", FONT4, 125, 100, WHITE, BLACK);
     ILI9488_DrawText("-Giovanni Costa de Almeida - 15004579", FONT2, 100, 125, WHITE, BLACK);
     ILI9488_DrawText("-Filipe Cerqueira - 8657605", FONT2, 100, 145, WHITE, BLACK);
     ILI9488_DrawText("-Tiago Borecki de Carvalho - 17150121", FONT2, 100, 165, WHITE, BLACK);
     ILI9488_DrawText("-Thiago Alexandre Rodrigues Pessoa - 15677789", FONT2, 100, 185, WHITE, BLACK);



  HAL_Delay(5000);


  // Limpa a tela
  ILI9488_FillScreen(BLACK);

  // Escreve texto com diferentes fontes
  ILI9488_DrawText("VELOCIDADE", FONT4, 10, 20, WHITE, BLACK);
  ILI9488_DrawText("SENTIDO:", FONT3, 10, 240, WHITE, BLACK);
  Bargraph_Init();  // ← Usando a função da biblioteca




  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  if(flag_calcular == 1)
	      {
	          // Desabilita interrupções temporariamente (segurança)
	          __disable_irq();

	          // Calcula o resultado
	          resultado = contador * 30;

	          // Reseta o contador
	          contador = 0;

	          // Limpa a flag
	          flag_calcular = 0;

	          // Reabilita interrupções
	          __enable_irq();
	      }

	  Bargraph_Update_Smart(adc_data, 40);  // ← Mostra porcentagem

	  Controlar_PonteH_Seguro();


		 Atualizar_Sinal();

			       // ===== Exibe o resultado no display =====
		 Exibir_Resultado();

			       // ===== Exibe o indicador de sinal (opcional) =====
		 Atualizar_Direcao_Smart(sinal);

			       // Delay para controlar a taxa de atualização
		 HAL_Delay(50);
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_MSI;
  RCC_OscInitStruct.MSIState = RCC_MSI_ON;
  RCC_OscInitStruct.MSICalibrationValue = 0;
  RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_6;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_MSI;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 40;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Common config
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV1;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc1.Init.OversamplingMode = DISABLE;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_6;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_2CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_1LINE;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_4;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 7;
  hspi1.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
  hspi1.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 80-1;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 3999;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_LOW;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */
  HAL_TIM_MspPostInit(&htim2);

}

/**
  * @brief TIM7 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM7_Init(void)
{

  /* USER CODE BEGIN TIM7_Init 0 */

  /* USER CODE END TIM7_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM7_Init 1 */

  /* USER CODE END TIM7_Init 1 */
  htim7.Instance = TIM7;
  htim7.Init.Prescaler = 7999;
  htim7.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim7.Init.Period = 65535;
  htim7.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim7) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim7, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM7_Init 2 */

  /* USER CODE END TIM7_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */
  GPIO_InitStruct.Pin = GPIO_PIN_3;
      GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;  // Interrupção na BORDA DE SUBIDA
      GPIO_InitStruct.Pull = GPIO_PULLDOWN;        // Pull-down (repouso em LOW)
      HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
      HAL_NVIC_SetPriority(EXTI15_10_IRQn, 5, 0);
         HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, LCD_CS_Pin|LCD_RST_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LCD_DC_GPIO_Port, LCD_DC_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : controle_Pin PA13 */
  GPIO_InitStruct.Pin = controle_Pin|GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PULSE_INPUT_Pin */
  GPIO_InitStruct.Pin = PULSE_INPUT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(PULSE_INPUT_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : PA4 */
  GPIO_InitStruct.Pin = GPIO_PIN_4;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : LCD_CS_Pin LCD_DC_Pin LCD_RST_Pin */
  GPIO_InitStruct.Pin = LCD_CS_Pin|LCD_DC_Pin|LCD_RST_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI3_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI3_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    static uint32_t ultimo_tempo = 0;
    uint32_t tempo_atual = HAL_GetTick();

    if(GPIO_Pin == GPIO_PIN_3)
    {
        // Debounce: ignora pulsos muito rápidos (< 50ms)
        if((tempo_atual - ultimo_tempo) > 20)
        {
            contador++;  // Incrementa o contador
            ultimo_tempo = tempo_atual;
        }
    }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if(htim->Instance == TIM7)
    {
        // Sinaliza que é hora de calcular
        flag_calcular = 1;


    }
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
