/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2026 STMicroelectronics.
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
#include "adc.h"
#include "dma.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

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

/* USER CODE BEGIN PV */
uint32_t encoder_cnt = 0;
uint8_t speed = 0;
uint8_t rx_data = 0;
uint8_t tx_data = 0;
char rx_bf[50];
char tx_bf[50];
uint8_t dir1 = 1;
uint8_t dir2 = 1;
uint32_t speed_tick = 0;
volatile uint16_t adcValue[2];
uint16_t bh_raw = 0;
uint16_t gas_adc = 0;
uint16_t cds_adc = 0;
uint16_t hum_adc = 0;
uint16_t tem_adc = 0;

float Temperature = 0.0f;
float Humidity = 0.0f;
uint8_t start_result;
uint8_t data[5] = { 0 };
uint32_t sensor_tick = 0;

uint8_t temp = 0;
uint8_t test_data = 0x01;
uint8_t button_flag = 0;
uint8_t tx_buf[4];
uint8_t rx_buf[6];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void delay_us(uint16_t us);
uint8_t dht11_start(void);
uint8_t dht11_read_byte(void);
/* USER CODE END 0 */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void) {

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
	MX_DMA_Init();
	MX_USART2_UART_Init();
	MX_ADC1_Init();
	MX_TIM2_Init();
	MX_USART3_UART_Init();
	MX_TIM1_Init();
	/* USER CODE BEGIN 2 */
	HAL_TIM_Base_Start(&htim1);
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, 1);
	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
	HAL_UART_Receive_IT(&huart3, &rx_data, 1);
	HAL_ADC_Start_DMA(&hadc1, adcValue[0], 2);
	/* USER CODE END 2 */

	/* Infinite loop */
	/* USER CODE BEGIN WHILE */
	while (1) {
		//********************//
		//****LIGHT SENSOR****//
		//********************//
		if (adcValue[0] <= 3000) {
			temp = 1;
			HAL_GPIO_WritePin(LIGHT1_GPIO_Port, LIGHT1_Pin, 1);
			HAL_GPIO_WritePin(LIGHT2_GPIO_Port, LIGHT2_Pin, 1);
		} else {
			temp = 0;
			HAL_GPIO_WritePin(LIGHT1_GPIO_Port, LIGHT1_Pin, 0);
			HAL_GPIO_WritePin(LIGHT2_GPIO_Port, LIGHT2_Pin, 0);
		}

		if (HAL_GetTick() - speed_tick > 10 && TIM2->CCR1 > 20
				&& TIM2->CCR2 > 20) {
			TIM2->CCR1 -= 100;
			TIM2->CCR2 -= 100;

			speed_tick = HAL_GetTick();
		}

		//********************//
		//*******motor********//
		//********************//

		if (rx_data) {
			if (rx_data == 0x01) {
				TIM2->CCR1 = 900;
				TIM2->CCR2 = 900;
				HAL_GPIO_WritePin(DIR1_GPIO_Port, DIR1_Pin, 1);
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, 0);
				HAL_GPIO_WritePin(DIR2_GPIO_Port, DIR2_Pin, 1);
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_10, 0);
			} else if (rx_data == 0x02) {
				HAL_GPIO_WritePin(DIR1_GPIO_Port, DIR1_Pin, dir1);
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, !dir1);
				HAL_GPIO_WritePin(DIR2_GPIO_Port, DIR2_Pin, !dir2);
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_10, dir2);
			} else if (rx_data == 0x04) {
				HAL_GPIO_WritePin(DIR1_GPIO_Port, DIR1_Pin, !dir1);
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, dir1);
				HAL_GPIO_WritePin(DIR2_GPIO_Port, DIR2_Pin, dir2);
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_10, !dir2);
			} else if (rx_data == 0x08) {
				HAL_GPIO_WritePin(DIR1_GPIO_Port, DIR1_Pin, 0);
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, 1);
				HAL_GPIO_WritePin(DIR2_GPIO_Port, DIR2_Pin, 0);
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_10, 1);
			} else if (rx_data == 0x10) {
				TIM2->CCR1 -= 900;
				TIM2->CCR2 -= 900;
			}
//			rx_data = 0x00;
		}

		if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == 0 && button_flag == 0) {
			button_flag = 1;
			test_data = test_data << 1;

			if (test_data == 0x20)
				test_data = 0x01;
		}
		if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == 1) {
			button_flag = 0;
		}

		if (HAL_GetTick() - sensor_tick >= 2000) {
			sensor_tick = HAL_GetTick();

			uint8_t cds_percent = (uint8_t) (((adcValue[0] * 100) / 4095));
			uint8_t gas_level;

			if (adcValue[1] < 1365)
				gas_level = 1;
			else if (adcValue[1] < 2730)
				gas_level = 2;
			else
				gas_level = 3;

			tx_buf[0] = (uint8_t) (Temperature);
			tx_buf[1] = (uint8_t) (Humidity);
			tx_buf[2] = cds_percent;
			tx_buf[3] = gas_level;
			HAL_UART_Transmit_IT(&huart3, &test_data, sizeof(test_data));
//			HAL_UART_Transmit_IT(&huart3, tx_buf, sizeof(tx_buf));
		}

		//********************//
		//******TEMP, HUM*****//
		//********************//

		if (dht11_start()) {
			for (int i = 0; i < 5; i++)
				data[i] = dht11_read_byte();

			if (data[4] == (data[0] + data[1] + data[2] + data[3])) {
				Humidity = (float) data[0] + (float) data[1] * 0.1f;
				Temperature = (float) data[2] + (float) data[3] * 0.1f;
			}
		}
		/* USER CODE END WHILE */

		/* USER CODE BEGIN 3 */
	}
	/* USER CODE END 3 */
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void) {
	RCC_OscInitTypeDef RCC_OscInitStruct = { 0 };
	RCC_ClkInitTypeDef RCC_ClkInitStruct = { 0 };
	RCC_PeriphCLKInitTypeDef PeriphClkInit = { 0 };

	/** Initializes the RCC Oscillators according to the specified parameters
	 * in the RCC_OscInitTypeDef structure.
	 */
	RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
	RCC_OscInitStruct.HSEState = RCC_HSE_ON;
	RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
	RCC_OscInitStruct.HSIState = RCC_HSI_ON;
	RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
	RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
	RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
		Error_Handler();
	}

	/** Initializes the CPU, AHB and APB buses clocks
	 */
	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
			| RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
	RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK) {
		Error_Handler();
	}
	PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
	PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
	if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK) {
		Error_Handler();
	}
}

/* USER CODE BEGIN 4 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
	if (huart->Instance == USART3) {
//		HAL_UART_Receive_IT(huart, rx_buf, 6);
		HAL_UART_Receive_IT(huart, &rx_data, 1);
		speed_tick = HAL_GetTick();
	}
}

void delay_us(uint16_t us) {
	__HAL_TIM_SET_COUNTER(&htim1, 0);
	while (__HAL_TIM_GET_COUNTER(&htim1) < us)
		;
}

uint8_t dht11_start(void) {
	GPIO_InitTypeDef GPIO_InitStruct = { 0 };
	GPIO_InitStruct.Pin = GPIO_PIN_0;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);
	HAL_Delay(18);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
	delay_us(40);
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
	delay_us(40);

	uint32_t timeout = 0;
	if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0) == GPIO_PIN_RESET) {
		while (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0) == GPIO_PIN_RESET) {
			if (timeout++ > 10000)
				return 0;
		}
		timeout = 0;
		while (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0) == GPIO_PIN_SET) {
			if (timeout++ > 10000)
				return 0;
		}
		return 1;
	}
	return 0;
}

uint8_t dht11_read_byte(void) {
	uint8_t byte = 0;
	for (int i = 0; i < 8; i++) {
		uint32_t timeout = 0;
		while (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0) == GPIO_PIN_RESET) {
			if (timeout++ > 10000)
				return 0;  // 타임아웃
		}
		delay_us(30);
		if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0) == GPIO_PIN_SET) {
			byte |= (1 << (7 - i));
			timeout = 0;
			while (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0) == GPIO_PIN_SET) {
				if (timeout++ > 10000)
					return 0;  // 타임아웃
			}
		}
	}
	return byte;
}
/* USER CODE END 4 */

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void) {
	/* USER CODE BEGIN Error_Handler_Debug */
	/* User can add his own implementation to report the HAL error return state */
	__disable_irq();
	while (1) {
	}
	/* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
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
