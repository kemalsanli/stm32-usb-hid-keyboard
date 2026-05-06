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
#include "usb_device.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
#include "ring_buffer.h"
#include "cmd_parser.h"
#include "hid_keyboard.h"
#include "led_status.h"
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
IWDG_HandleTypeDef hiwdg;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
ring_buffer_t g_uart_rx;
static uint8_t g_uart_rx_byte;       /* one-byte landing pad for HAL_UART_Receive_IT */
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_IWDG_Init(void);
/* USER CODE BEGIN PFP */
/* huart2 is already declared at file scope by CubeMX (a few lines above). */

/* Blocking TX with a 100 ms timeout. Fine for boot banner and short
 * OK/ERR responses (<1 ms wire time at 115200 baud). Revisit (DMA / IT)
 * if response throughput grows or wire conditions become flaky. */
static void uart_send(const char *s) {
    HAL_UART_Transmit(&huart2, (uint8_t *)s, (uint16_t)strlen(s), 100);
}

/* Watchdog-safe blocking delay. Splits the wait into <=500 ms chunks so
 * the IWDG (1 s reload) doesn't trip on long DELAY commands (parser caps
 * at 5000 ms). hiwdg is at file scope already, no extern needed. */
static void delay_with_pet(uint16_t total_ms) {
    while (total_ms > 0) {
        uint16_t step = total_ms > 500 ? 500 : total_ms;
        HAL_Delay(step);
        HAL_IWDG_Refresh(&hiwdg);
        total_ms -= step;
    }
}

/* g_uart_rx is at file scope above (USER CODE BEGIN PV). */

/* Emit the appropriate reply on USART2 for a parser-stage result.
 * Runtime errors (NO_USB, USB_TIMEOUT, OVERRUN) are emitted directly
 * by the caller in execute(); this only handles parser-side outcomes. */
static void reply_for_parse(cmd_result_t r) {
    switch (r) {
        case CMD_OK:           uart_send("OK\n");          break;
        case CMD_ERR_PARSE:    uart_send("ERR PARSE\n");   led_error_flash(); break;
        case CMD_ERR_UNKNOWN:  uart_send("ERR UNKNOWN\n"); led_error_flash(); break;
        case CMD_ERR_ARG:      uart_send("ERR ARG\n");     led_error_flash(); break;
    }
}

/* Execute a successfully-parsed command. Always emits exactly one reply line
 * on USART2 (OK, ERR NO_USB, or ERR USB_TIMEOUT) and returns. The return
 * value is always CMD_OK; the caller (the WHILE loop) discards it via (void).
 * Keeping the return type as cmd_result_t makes grep for `cmd_result_t` find
 * every reply path in the module — change to void if that ever becomes
 * cosmetic noise instead of useful navigation. */
static cmd_result_t execute(const command_t *cmd) {
    if (cmd->kind == CMD_COMMENT) {
        uart_send("OK\n");
        return CMD_OK;
    }
    if (cmd->kind == CMD_DELAY) {
        delay_with_pet(cmd->delay_ms);
        uart_send("OK\n");
        led_activity_flash();
        return CMD_OK;
    }
    if (!hid_kb_is_ready()) {
        uart_send("ERR NO_USB\n");
        led_error_flash();
        return CMD_OK;
    }
    bool ok = false;
    switch (cmd->kind) {
        case CMD_STRING: ok = hid_kb_send_string(cmd->text);                      break;
        case CMD_KEY:
        case CMD_RAW:    ok = hid_kb_send_raw(cmd->hid_keycode);                  break;
        case CMD_MOD:    ok = hid_kb_send_chord(cmd->mod_mask, cmd->hid_keycode); break;
        default:         ok = false;  /* unreachable: cmd_parse only emits STRING/KEY/RAW/MOD on this path */
    }
    if (ok) {
        uart_send("OK\n");
        led_activity_flash();
    } else {
        uart_send("ERR USB_TIMEOUT\n");
        led_error_flash();
    }
    return CMD_OK;
}
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
  MX_IWDG_Init();
  MX_USB_DEVICE_Init();
  /* USER CODE BEGIN 2 */
  /* Defense-in-depth: confirm SYSCLK actually came up on HSE-driven PLL at
   * 168 MHz. SystemClock_Config() above relies on HSEState=RCC_HSE_ON in the
   * .ioc surviving every CubeMX regen — if a future tool version drops it
   * again, HAL_RCC_OscConfig would have already failed into Error_Handler.
   * This guard catches any other clock-tree drift before USB/UART subtle
   * timing failures appear later. */
  if (HAL_RCC_GetSysClockFreq() != 168000000U ||
      __HAL_RCC_GET_SYSCLK_SOURCE() != RCC_CFGR_SWS_PLL) {
    Error_Handler();
  }

  /* Module init */
  rb_init(&g_uart_rx);
  led_init();
  hid_kb_init();

  /* Arm USART2 RX byte interrupt — ISR pushes each received byte into the
   * ring buffer; the super-loop drains it. If the very first arm fails,
   * nothing else can recover, so we hard-fail. */
  if (HAL_UART_Receive_IT(&huart2, &g_uart_rx_byte, 1) != HAL_OK) {
    Error_Handler();
  }

  /* Boot banner — signals to the ESP32 that we're alive. */
  uart_send("BOOT OK\n");
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  static char line_buf[256];
  while (1)
  {
    HAL_IWDG_Refresh(&hiwdg);
    led_heartbeat_tick();
    led_animations_tick();
    led_usb_set(hid_kb_is_ready());

    if (rb_take_overrun(&g_uart_rx)) {
        uart_send("ERR OVERRUN\n");
        led_error_flash();
    }

    if (rb_pop_line(&g_uart_rx, line_buf, sizeof line_buf)) {
        command_t cmd;
        cmd_result_t r = cmd_parse(line_buf, &cmd);
        if (r == CMD_OK) {
            (void)execute(&cmd);
        } else {
            reply_for_parse(r);
        }
    } else if (rb_take_oversize(&g_uart_rx)) {
        /* rb_pop_line returned false AND drained an oversize line: emit
         * ERR PARSE so the ESP32's half-duplex loop doesn't wedge waiting
         * for a reply. (A plain "no line yet" leaves the flag clear.) */
        uart_send("ERR PARSE\n");
        led_error_flash();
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_LSI|RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.LSIState = RCC_LSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief IWDG Initialization Function
  * @param None
  * @retval None
  */
static void MX_IWDG_Init(void)
{

  /* USER CODE BEGIN IWDG_Init 0 */

  /* USER CODE END IWDG_Init 0 */

  /* USER CODE BEGIN IWDG_Init 1 */

  /* USER CODE END IWDG_Init 1 */
  hiwdg.Instance = IWDG;
  hiwdg.Init.Prescaler = IWDG_PRESCALER_32;
  hiwdg.Init.Reload = 1000;
  if (HAL_IWDG_Init(&hiwdg) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN IWDG_Init 2 */

  /* USER CODE END IWDG_Init 2 */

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
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, LD4_GREEN_Pin|LD3_ORANGE_Pin|LD5_RED_Pin|LD6_BLUE_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : LD4_GREEN_Pin LD3_ORANGE_Pin LD5_RED_Pin LD6_BLUE_Pin */
  GPIO_InitStruct.Pin = LD4_GREEN_Pin|LD3_ORANGE_Pin|LD5_RED_Pin|LD6_BLUE_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == USART2) {
        rb_push(&g_uart_rx, g_uart_rx_byte);
        /* Re-arm. If this fails the RX path silently dies, so flash the error
         * LED as a visible breadcrumb. led_error_flash() is ISR-safe. */
        if (HAL_UART_Receive_IT(&huart2, &g_uart_rx_byte, 1) != HAL_OK) {
            led_error_flash();
        }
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
  /* Panic indicator: light LD5 (red, PD14) so we can tell apart "Error_Handler
   * fired" from "firmware never booted". Re-init the pin from scratch in case
   * Error_Handler was hit before MX_GPIO_Init ran (e.g. clock config failed). */
  __HAL_RCC_GPIOD_CLK_ENABLE();
  GPIOD->MODER  &= ~(0x3UL << (14U * 2U));
  GPIOD->MODER  |=  (0x1UL << (14U * 2U));   /* PD14 → general purpose output */
  GPIOD->BSRR    =  (1UL   <<  14U);          /* PD14 high → LD5 on */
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
