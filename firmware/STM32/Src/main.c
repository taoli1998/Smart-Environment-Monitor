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
#include "adc.h"
#include "dma.h"
#include "i2c.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "ssd1306.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define DHT_PORT GPIOB
#define DHT_PIN  GPIO_PIN_5
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
extern ADC_HandleTypeDef hadc1;
extern UART_HandleTypeDef huart2;
extern UART_HandleTypeDef huart3;

uint16_t soil_raw = 0;
uint16_t light_raw = 0;
uint16_t noise_raw = 0;

float soil_pct = 0.0f;
float light_pct = 0.0f;
float noise_pct = 0.0f;

uint8_t presence = 0;

int dht_temp = 0;
int dht_hum = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

//print
struct _FILE
{
	int handle;
};

FILE __stdout;

int fputc(int ch, FILE *f)
{
	uint8_t temp[1] = {ch};
	HAL_UART_Transmit(&huart2, temp, 1, 2);
	return ch;
}

float adc_to_present(uint16_t raw){
	if(raw > 4095) raw = 4095;
	return (100.0f * raw) / 4095.0f;
}

void Read_AnalogSensors(void){
	HAL_ADC_Start(&hadc1);
	
	HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
	soil_raw = HAL_ADC_GetValue(&hadc1);
	
	HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
	light_raw = HAL_ADC_GetValue(&hadc1);
	
	HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
	noise_raw = HAL_ADC_GetValue(&hadc1);
	
	HAL_ADC_Stop(&hadc1);
	
	soil_pct = adc_to_present(soil_raw);
	light_pct = adc_to_present(light_raw);
	noise_pct = adc_to_present(noise_raw);
}

void Read_Presence(void){
	GPIO_PinState s = HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13);
	presence = (s == GPIO_PIN_RESET) ? 1 : 0;
}

//show message on oled
void OLED_DrawBar(uint8_t x, uint8_t y, uint8_t width, uint8_t height, float percent)
{
    if (percent < 0.0f)  percent = 0.0f;
    if (percent > 100.0f) percent = 100.0f;

    uint8_t filled = (uint8_t)((percent / 100.0f) * width + 0.5f);

    // Clear bar area
    for (uint8_t j = 0; j < height; j++) {
        for (uint8_t i = 0; i < width; i++) {
            ssd1306_DrawPixel(x + i, y + j, Black);
        }
    }

    // Draw filled part
    for (uint8_t j = 0; j < height; j++) {
        for (uint8_t i = 0; i < filled; i++) {
            ssd1306_DrawPixel(x + i, y + j, White);
        }
    }
}

void OLED_ShowSensors(void)
{
    char line[32];

    ssd1306_Fill(Black);
	
		ssd1306_SetCursor(0, 0);
		sprintf(line, "ENVIRONMENT LIVE:");
		ssd1306_WriteString(line, White);
	
    // Line 1: Temperature & humidity
    ssd1306_SetCursor(0, 20);
    sprintf(line, "TEMP:%2dC HUM:%2d%%", dht_temp, dht_hum);
    ssd1306_WriteString(line, White);

    // ---- Soil ----
    ssd1306_SetCursor(0, 30);
    sprintf(line, "SOIL:%3.0f%%", soil_pct);
    ssd1306_WriteString(line, White);
    OLED_DrawBar(70, 30, 70, 6, soil_pct);   // x=50, width=70, height=6

    // ---- Light ----
    ssd1306_SetCursor(0, 40);
    sprintf(line, "LIGHT:%3.0f%%", light_pct);
    ssd1306_WriteString(line, White);
    OLED_DrawBar(70, 40, 70, 6, light_pct);

    // ---- Noise ----
    ssd1306_SetCursor(0, 50);
    sprintf(line, "NOISE:%3.0f%%", noise_pct);
    ssd1306_WriteString(line, White);
    OLED_DrawBar(70, 50, 70, 6, noise_pct);

    // ---- IR presence ----
    ssd1306_SetCursor(0, 10);
    sprintf(line, "IR:%s", presence ? "YES" : "NO");
    ssd1306_WriteString(line, White);

    ssd1306_UpdateScreen();
}

void OLED_ShowAlert(void)
{
    ssd1306_Fill(Black);

    ssd1306_SetCursor(10, 20);
    ssd1306_WriteString("!! ALERT !!", White);

    ssd1306_SetCursor(0, 40);
    ssd1306_WriteString("PRESENCE DETECTED", White);

    ssd1306_UpdateScreen();
}

//print using uart
void Debug_Print(void)
{
    char buf[160];
    int len = snprintf(buf, sizeof(buf),
                       "T=%dC H=%d%%  Soil=%4u(%.1f%%)  Light=%4u(%.1f%%)  Noise=%4u(%.1f%%)  Presence=%d\r\n",
                       dht_temp, dht_hum,
                       soil_raw,  soil_pct,
                       light_raw, light_pct,
                       noise_raw, noise_pct,
                       presence);
    HAL_UART_Transmit(&huart2, (uint8_t*)buf, len, HAL_MAX_DELAY);
}


void DWT_Init(void)
{
    // Enable DWT cycle counter
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

void delay_us(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = (SystemCoreClock / 1000000U) * us;
    while ((DWT->CYCCNT - start) < ticks) {
        // busy wait
    }
}

// Switch PB5 to OUTPUT (push-pull, low)
static void DHT11_SetPinOutput(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin   = DHT_PIN;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(DHT_PORT, &GPIO_InitStruct);
}

// Switch PB5 to INPUT (floating)
static void DHT11_SetPinInput(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin  = DHT_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(DHT_PORT, &GPIO_InitStruct);
}

static void DHT11_Start(void)
{
    DHT11_SetPinOutput();
    HAL_GPIO_WritePin(DHT_PORT, DHT_PIN, GPIO_PIN_RESET); // pull low
    HAL_Delay(20);    // at least 18ms
    HAL_GPIO_WritePin(DHT_PORT, DHT_PIN, GPIO_PIN_SET);   // pull high
    delay_us(30);
    DHT11_SetPinInput(); // release to let sensor respond
}

// returns 1 if sensor responds, 0 if not
static uint8_t DHT11_CheckResponse(void)
{
    uint8_t resp = 0;
    uint32_t timeout = 0;

    // First low 80us
    while (HAL_GPIO_ReadPin(DHT_PORT, DHT_PIN) == GPIO_PIN_SET) {
        if (timeout++ > 200) return 0;
        delay_us(1);
    }

    timeout = 0;
    while (HAL_GPIO_ReadPin(DHT_PORT, DHT_PIN) == GPIO_PIN_RESET) {
        if (timeout++ > 200) return 0;
        delay_us(1);
    }

    // then high 80us
    timeout = 0;
    while (HAL_GPIO_ReadPin(DHT_PORT, DHT_PIN) == GPIO_PIN_SET) {
        if (timeout++ > 200) return 0;
        delay_us(1);
    }

    resp = 1;
    return resp;
}

static uint8_t DHT11_ReadByte(void)
{
    uint8_t i, byte = 0;
    for (i = 0; i < 8; i++) {
        // wait for low->high start of bit
        uint32_t timeout = 0;
        while (HAL_GPIO_ReadPin(DHT_PORT, DHT_PIN) == GPIO_PIN_RESET) {
            if (timeout++ > 200) break;
            delay_us(1);
        }

        // measure high pulse length
        delay_us(30); // sample around 30us after rising edge

        if (HAL_GPIO_ReadPin(DHT_PORT, DHT_PIN) == GPIO_PIN_SET) {
            byte |= (1 << (7 - i));  // bit is '1'
        }

        // wait for line to go low again
        timeout = 0;
        while (HAL_GPIO_ReadPin(DHT_PORT, DHT_PIN) == GPIO_PIN_SET) {
            if (timeout++ > 200) break;
            delay_us(1);
        }
    }
    return byte;
}

// returns 1 on success, 0 on checksum failure or no response
uint8_t DHT11_ReadData(int *temperature, int *humidity)
{
    uint8_t rh_int, rh_dec, t_int, t_dec, sum, chk;

    DHT11_Start();
    if (!DHT11_CheckResponse()) {
        return 0;
    }

    rh_int = DHT11_ReadByte();
    rh_dec = DHT11_ReadByte();
    t_int  = DHT11_ReadByte();
    t_dec  = DHT11_ReadByte();
    chk    = DHT11_ReadByte();

    sum = rh_int + rh_dec + t_int + t_dec;
    if (sum != chk) {
        return 0;
    }

    *humidity    = rh_int;  // DHT11: integer only
    *temperature = t_int;

    return 1;
}

void Send_to_ESP32(void){
	char buffer[128];
	int n = snprintf(buffer, sizeof(buffer),
                     "T=%d,H=%d,SO=%.0f,LI=%.0f,NO=%.0f,P=%d\n",
                     dht_temp, dht_hum,
                     soil_pct, light_pct, noise_pct,
                     presence);
	HAL_UART_Transmit(&huart3, (uint8_t*)buffer, n, 50);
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
  MX_DMA_Init();
  MX_USART2_UART_Init();
  MX_ADC1_Init();
  MX_I2C1_Init();
  MX_USART3_UART_Init();
  /* USER CODE BEGIN 2 */
	DWT_Init();
	ssd1306_Init();
	ssd1306_Fill(Black);

	ssd1306_SetCursor(0, 0);
	ssd1306_WriteString("OLED READY!", White);
	ssd1306_UpdateScreen();
	HAL_Delay(1000);
	
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
		
		Read_AnalogSensors();
		Read_Presence();

		int t, h;
		if(DHT11_ReadData(&t, &h)){
			dht_temp = t;
			dht_hum = h;
		}
		Debug_Print();
		Send_to_ESP32();
		//printf("Hello\n\r");
		
		if (presence) {
        OLED_ShowAlert();      // big �PRESENCE DETECTED�
    } else {
        OLED_ShowSensors();    // your normal ENVIRONMENT LIVE screen
    }

    HAL_Delay(1000);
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
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 180;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Activate the Over-Drive mode
  */
  if (HAL_PWREx_EnableOverDrive() != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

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
