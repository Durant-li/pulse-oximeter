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
#include <math.h>
#include "ppg_hr.h"
#include <stdio.h>
#include "ssd1306.h"
#include "fonts.h"

const uint8_t HEART1_16x16[] = {
    0x0C, 0x30,  //     00001100 00110000
    0x1E, 0x78,  //     00011110 01111000
    0x3F, 0xFC,  //     00111111 11111100
    0x7F, 0xFE,  //     01111111 11111110
    0x7F, 0xFE,  //     01111111 11111110
    0x3F, 0xFC,  //     00111111 11111100
    0x1F, 0xF8,  //     00011111 11111000
    0x0F, 0xF0,  //     00001111 11110000
    0x07, 0xE0,  //     00000111 11100000
    0x03, 0xC0,  //     00000011 11000000
    0x01, 0x80,  //     00000001 10000000
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00
};

const uint8_t HEART2_16x16[] = {
    0x0E, 0x70,
    0x3F, 0xF8,
    0x7F, 0xFC,
    0xFF, 0xFE,
    0xFF, 0xFE,
    0x7F, 0xFC,
    0x3F, 0xF8,
    0x1F, 0xF0,
    0x0F, 0xE0,
    0x07, 0xC0,
    0x03, 0x80,
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00
};

const uint8_t HEART3_16x16[] = {
    0x1E, 0x78,
    0x7F, 0xFC,
    0xFF, 0xFE,
    0xFF, 0xFE,
    0xFF, 0xFE,
    0xFF, 0xFE,
    0x7F, 0xFC,
    0x3F, 0xF8,
    0x1F, 0xF0,
    0x0F, 0xE0,
    0x07, 0xC0,
    0x03, 0x80,
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00
};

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

I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim1;
TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
volatile uint8_t spo2_ready = 0;
//uint8_t wave_ppg[128];

volatile uint16_t ADC_A = 0;   // TIA / DC
volatile uint16_t ADC_B = 0;   // PPG 输出 AC+DC
volatile uint16_t RedView = 0;   // last RED sample (for SWV plot)
volatile uint16_t IrView  = 0;   // last IR sample (for SWV plot)


#define BUF_LEN 128           // 每种颜色存多少个点

// ====== 心率 FFT 部分（照 fft main.c 的接口来） ======
#define HR_FS 80.0f          // IR 有效采样率，大约 100Hz
#define HR_N  256          // FFT 点数，跟 demo 一样用 256

float    ir_hr_buf[HR_N];     // 等价于 demo 里的 ppg_buffer
uint16_t ir_hr_idx = 0;       // 当前已经采了多少个 IR 点

float heart_rate_bpm_raw  = 0.0f;   // PPG_CalcHeartRate 返回的原始 HR
float heart_rate_bpm      = 0.0f;   // 用 demo 里的 hr_smooth 来显示
float heart_rate_snr_db   = 0.0f;   // SNR，调试用，不显示也行

// 分别存 Red / IR 的 DC（TIA）和 AC+DC（PPG output）
volatile uint16_t red_dc_buf[BUF_LEN];
volatile uint16_t ir_dc_buf[BUF_LEN];
volatile uint16_t red_buf[BUF_LEN];
volatile uint16_t ir_buf[BUF_LEN];

volatile uint16_t red_idx = 0;
volatile uint16_t ir_idx  = 0;

// 计算结果（在 Live Expressions 里可以直接看）
float red_DC = 0.0f, ir_DC = 0.0f;
float red_AC = 0.0f, ir_AC = 0.0f;
float ratio_R = 0.0f;
float spo2    = 0.0f;
uint32_t last_wave_update = 0;   // 上次更新波形的时刻
uint8_t signal_ok = 0;   // 0=无有效波形，1=有有效波形
uint8_t wave_phase = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_TIM1_Init(void);
static void MX_TIM2_Init(void);
static void MX_ADC1_Init(void);
static void MX_I2C1_Init(void);
/* USER CODE BEGIN PFP */
void OLED_ShowInitScreen(void);
void OLED_ShowKeepFingerStill(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void compute_ac_dc(const volatile uint16_t *buf, uint16_t len,
                          float *AC, float *DC)
{
    uint32_t sum = 0;
    uint16_t minv = 0xFFFF;
    uint16_t maxv = 0;

    for (uint16_t i = 0; i < len; i++)
    {
        uint16_t v = buf[i];
        sum += v;
        if (v < minv) minv = v;
        if (v > maxv) maxv = v;
    }

    *DC = (float)sum / (float)len;
    *AC = (float)(maxv - minv) / 2.0f;   // 半幅（峰-谷的一半）
}

void OLED_ShowSpO2(void)
{
    int spo2_int = (int)(spo2 + 0.5f);
    if (spo2_int > 99) spo2_int = 99;
    if (spo2_int < 0)  spo2_int = 0;

    int hr_int = (int)(heart_rate_bpm + 0.5f);
    if (hr_int < 0)   hr_int = 0;
    if (hr_int > 250) hr_int = 250;

    char buf[8];

    // ==== 整屏清黑 ====
    ssd1306_Fill(Black);

    // ==== 顶部文字：SpO2 ====
    ssd1306_SetCursor(0, 0);
    ssd1306_WriteString("SpO2", Font_7x10, White);

    sprintf(buf, "%2d", spo2_int);
    ssd1306_SetCursor(40, 0);
    ssd1306_WriteString(buf, Font_7x10, White);

    ssd1306_SetCursor(70, 0);
    ssd1306_WriteString("%", Font_7x10, White);

    // ==== 第二行：HR ====
    ssd1306_SetCursor(0, 20);
    ssd1306_WriteString("HR", Font_7x10, White);

    sprintf(buf, "%3d", hr_int);
    ssd1306_SetCursor(40, 20);
    ssd1306_WriteString(buf, Font_7x10, White);

    ssd1306_SetCursor(80, 20);
    ssd1306_WriteString("bpm", Font_7x10, White);

    // ==== 底部：假 PPG 或 直线 ====
    uint8_t y_base = 40;   // 下半屏起始Y
    uint8_t h      = 24;   // 波形占用高度 24 像素 (Y:40~63)

    if (signal_ok)
    {
        // 一周期 40 点，带一大一小两个峰
        static const uint8_t demo_ppg[40] = {
            // 低 → 大峰上升
            3,5,7,10,14,18,21,23,  // 大峰顶附近
            22,20,18,16,14,13,12,  // 回落
            11,10, 9, 8, 7,        // 谷底附近
            // 小峰上升
            8,10,12,14,16,17,16,15,
            13,11, 9, 8, 7, 6, 5, 4,
            4, 4, 4, 4             // 回到基线
        };

        for (uint8_t x = 0; x < 128; x++)
        {
            // 根据 wave_phase 做水平滚动
            uint8_t idx = (x + wave_phase) % 40;
            uint8_t amp = demo_ppg[idx];     // 0~大约23

            // 把 0~(h-1) 映射到底部区域，越大越高
            if (amp >= h) amp = h - 1;
            uint8_t y = y_base + (h - 1 - amp);

            if (y < 64)
                ssd1306_DrawPixel(x, y, White);
        }

        // 每次刷新向左移动 2 像素（看着不那么慢）
        wave_phase = (wave_phase + 2) % 40;
    }
    else
    {
        // 没有信号：画一条中间水平直线
        uint8_t y_line = y_base + h / 2;
        for (uint8_t x = 0; x < 128; x++)
        {
            ssd1306_DrawPixel(x, y_line, White);
        }
    }

    ssd1306_UpdateScreen();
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
  MX_USART2_UART_Init();
  MX_TIM1_Init();
  MX_TIM2_Init();
  MX_ADC1_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */

 HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);//Master LED
 HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);//Slaver LED

 ssd1306_Init();
  ssd1306_Fill(Black);

  ssd1306_SetCursor(28, 10);
  ssd1306_WriteString("Oximeter", Font_7x10, White);


  uint8_t x = 56;     // 心形X位置
  uint8_t y = 52;     // 心形Y位置

  ssd1306_DrawBitmap(x, y, HEART1_16x16, 16, 16, White);
  ssd1306_UpdateScreen();
  HAL_Delay(150);

  ssd1306_DrawBitmap(x, y, HEART2_16x16, 16, 16, White);
  ssd1306_UpdateScreen();
  HAL_Delay(150);

  ssd1306_DrawBitmap(x, y, HEART3_16x16, 16, 16, White);
  ssd1306_UpdateScreen();
  HAL_Delay(500);

  ssd1306_UpdateScreen();
  OLED_ShowInitScreen();

  // 初始化心率 FFT 模块
  PPG_HR_Init(HR_N, HR_FS);

  uint8_t finger_ok = 0;

  uint32_t last_oled_update = 0;


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	     // 1) 启动一次“两通道扫描”
	     HAL_ADC_Start(&hadc1);

	     // ---- 第一次转换：Rank 1 = TIA / DC ----
	     HAL_ADC_PollForConversion(&hadc1, 10);
	     ADC_A = HAL_ADC_GetValue(&hadc1);

	     // ---- 第二次转换：Rank 2 = PPG Output / AC+DC ----
	     HAL_ADC_PollForConversion(&hadc1, 10);
	     ADC_B = HAL_ADC_GetValue(&hadc1);

	     HAL_ADC_Stop(&hadc1);

	     // 2) 用 TIM1 计数器判断现在是 Red 窗口还是 IR 窗口
	     uint16_t cnt = __HAL_TIM_GET_COUNTER(&htim1);  // 0~999

	     // 假设: 0~499 = Red LED 亮, 500~999 = IR LED 亮
	     // 如果你们电路正好相反，就把两个分支里“red”和“ir”的内容对调
	     if (cnt < 500)
	     {
	         // ⭐ 实际上是 IR 窗口
	         uint16_t i = ir_idx % BUF_LEN;
	         ir_dc_buf[i] = ADC_A;
	         ir_buf[i]    = ADC_B;
	         ir_idx++;

	         IrView = ADC_B;

	         if (ir_hr_idx < HR_N)
	             {
	                 ir_hr_buf[ir_hr_idx] = (float)ADC_B;
	                 ir_hr_idx++;
	             }
	     }
	     else
	     {
	         // ⭐ 实际上是 RED 窗口
	         uint16_t i = red_idx % BUF_LEN;
	         red_dc_buf[i] = ADC_A;
	         red_buf[i]    = ADC_B;
	         red_idx++;

	         RedView = ADC_B;
	     }


	     // 3) 当 Red/IR 两个 buffer 都满了一圈，就算一次 AC/DC 和 SpO2
	     if ((red_idx >= BUF_LEN) && (ir_idx >= BUF_LEN))
	     {
	         red_idx = 0;
	         ir_idx  = 0;

	         float dummy;

	         // DC 用 TIA（更干净的 DC）
	         compute_ac_dc(red_dc_buf, BUF_LEN, &dummy, &red_DC);
	         compute_ac_dc(ir_dc_buf,  BUF_LEN, &dummy, &ir_DC);

	         // AC 用放大后的 PPG 输出
	         compute_ac_dc(red_buf, BUF_LEN, &red_AC, &dummy);
	         compute_ac_dc(ir_buf,  BUF_LEN, &ir_AC,  &dummy);

	         // ★★★★★ 手指稳定检测 ★★★★★
	         float stability = ir_AC / ir_DC;   // 比值 = 波形强度指标

	         if (stability < 0.01f)   // 阈值可调（1%）
	         {
	             finger_ok = 0;       // 手没贴好
	         }
	         else
	         {
	             finger_ok = 1;       // 手势稳定，波形可信
	         }


	         if (red_DC > 0.0f && ir_DC > 0.0f && ir_AC > 0.0f)
	         {
	             ratio_R = (red_AC / red_DC) / (ir_AC / ir_DC);

	             spo2    = 115.0f - 25.0f * ratio_R;   // 课件里的经验公式

	             // ⭐ 限幅：最大 99.9，最小 0
	                    if (spo2 > 99.9f)
	                        spo2 = 99.9f;
	                    else if (spo2 < 0.0f)
	                        spo2 = 0.0f;
	         }
	         else
	         {
	             ratio_R = 0.0f;
	             spo2    = 0.0f;
	         }

	         spo2_ready = 1;
	         // 这里如果需要，可以用 printf/ITM 打印 spo2，或者只在 Live Expressions 里看
	         //printf("redAC=%.1f redDC=%.1f  irAC=%.1f irDC=%.1f  R=%.3f  SpO2=%.1f\r\n", red_AC, red_DC, ir_AC, ir_DC, ratio_R, spo2);
	       }

	     // ====== 心率 FFT：当 IR 点数累积到 HR_N，就算一次 ======
	     if (ir_hr_idx >= HR_N)
	     {
	         // 临时变量：平滑后的 HR 和 SNR
	         float hr_smooth = 0.0f;
	         float snr_db    = 0.0f;

	         // 1) 用库函数计算心率（原始 + 平滑 + SNR）
	         heart_rate_bpm_raw = PPG_CalcHeartRate(ir_hr_buf, &hr_smooth, &snr_db);

	         // 2) 重采下一帧
	         ir_hr_idx = 0;

	         // 3) 保存 SNR（想看就在 Live Expressions 里加）
	         heart_rate_snr_db = snr_db;

	         // 4) 用平滑后的 hr_smooth 作为展示用心率，
	         //    并做一个简单的生理范围限制（40~180 bpm 以外就当 0）
	         if (hr_smooth >= 40.0f && hr_smooth <= 180.0f)
	         {
	             heart_rate_bpm = hr_smooth;
	         }
	         else
	         {
	             heart_rate_bpm = 0.0f;  // 比如手指拿开 / 信号很差时
	         }
	     }


	     // 4) ★★★ 在这里决定要不要刷新 OLED ★★★
	     //    条件： (1) spo2_ready=1   (2) 距离上次刷新时间 > 200ms
	     uint32_t now = HAL_GetTick();  // 从上电开始到现在的毫秒数
	     if (spo2_ready && (now - last_oled_update > 200))
	     {
	         // 根据当前的 spo2 和 heart_rate_bpm 判断“有没有检测到波形”
	         if (spo2 > 80.0f && heart_rate_bpm >= 40.0f && heart_rate_bpm <= 180.0f)
	         {
	             signal_ok = 1;   // 显示“假心率波形”
	         }
	         else
	         {
	             signal_ok = 0;   // 显示空闲直线
	         }

	         if (finger_ok == 0)
	         {
	             OLED_ShowKeepFingerStill();
	         }
	         else
	         {
	             OLED_ShowSpO2();
	         }

	         last_oled_update = now;    // 记录这次刷新的时间
	         spo2_ready = 0;            // 用完这次数据，等待下一轮计算
	     }

	         // 5) 适当延时，控制采样频率
	         HAL_Delay(1);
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 10;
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

  ADC_MultiModeTypeDef multimode = {0};
  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Common config
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV1;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.ScanConvMode = ADC_SCAN_ENABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.NbrOfConversion = 2;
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

  /** Configure the ADC multi-mode
  */
  multimode.Mode = ADC_MODE_INDEPENDENT;
  if (HAL_ADCEx_MultiModeConfigChannel(&hadc1, &multimode) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_2CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_2;
  sConfig.Rank = ADC_REGULAR_RANK_2;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x10D19CE4;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 1000-1;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 1000-1;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_OC_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_OC3REF;
  sMasterConfig.MasterOutputTrigger2 = TIM_TRGO2_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 500-1;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_ACTIVE;
  if (HAL_TIM_OC_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_3) != HAL_OK)
  {
    Error_Handler();
  }
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
  sBreakDeadTimeConfig.DeadTime = 0;
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
  sBreakDeadTimeConfig.BreakFilter = 0;
  sBreakDeadTimeConfig.Break2State = TIM_BREAK2_DISABLE;
  sBreakDeadTimeConfig.Break2Polarity = TIM_BREAK2POLARITY_HIGH;
  sBreakDeadTimeConfig.Break2Filter = 0;
  sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;
  if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */
  HAL_TIM_MspPostInit(&htim1);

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
  TIM_SlaveConfigTypeDef sSlaveConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 1000-1;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 1000-1;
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
  sSlaveConfig.SlaveMode = TIM_SLAVEMODE_TRIGGER;
  sSlaveConfig.InputTrigger = TIM_TS_ITR0;
  if (HAL_TIM_SlaveConfigSynchro(&htim2, &sSlaveConfig) != HAL_OK)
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
  sConfigOC.Pulse = 500-1;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */
  HAL_TIM_MspPostInit(&htim2);

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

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

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LD2_Pin */
  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

// 重定向 printf 到 USART2
// 注意：工程里不要再有另一个 _write 的实现，否则会“重定义”报错
int _write(int file, char *ptr, int len)
{
    // 把要输出的内容通过 UART2 发出去
    HAL_UART_Transmit(&huart2, (uint8_t *)ptr, len, HAL_MAX_DELAY);
    return len;
}

void OLED_ShowInitScreen(void)
{
    ssd1306_Fill(Black);

    // 主提示语
    ssd1306_SetCursor(45, 18);  // X,Y 可以调整
    ssd1306_WriteString("Please", Font_6x8, White);

    ssd1306_SetCursor(1, 32);
    ssd1306_WriteString(" keep finger still", Font_7x10, White);

    // 第一次更新屏幕
    ssd1306_UpdateScreen();

    // 心跳动画位置
    uint8_t x = 56;
    uint8_t y = 52;

    // 播放 1 次或 2 次心跳动画
    for(int i = 0; i < 2; i++){
        ssd1306_DrawBitmap(x, y, HEART1_16x16, 16, 16, White);
        ssd1306_UpdateScreen();
        HAL_Delay(130);

        ssd1306_DrawBitmap(x, y, HEART2_16x16, 16, 16, White);
        ssd1306_UpdateScreen();
        HAL_Delay(130);

        ssd1306_DrawBitmap(x, y, HEART3_16x16, 16, 16, White);
        ssd1306_UpdateScreen();
        HAL_Delay(130);
    }

    // 稍微停一下，让模拟电路充电完全稳定
    HAL_Delay(300);
}

void OLED_ShowKeepFingerStill(void)
{
    ssd1306_Fill(Black);
    ssd1306_SetCursor(5, 20);
    ssd1306_WriteString("Please", Font_7x10, White);
    ssd1306_SetCursor(5, 40);
    ssd1306_WriteString("Keep finger still", Font_7x10, White);
    ssd1306_UpdateScreen();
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
