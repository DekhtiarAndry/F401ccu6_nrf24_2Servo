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
#include "string.h"
#include "stdio.h"
#include <math.h> // Додайте цю бібліотеку


/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
#define ACCELERATION_STEP 10

#define JOYSTICK_DEAD_ZONE 100

int16_t current_forward_speed = 0;
int16_t current_rotation_speed = 0;

// Константи для кроку прискорення. 
#define FORWARD_ACCELERATION_STEP 10
#define ROTATION_ACCELERATION_STEP 10
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

SPI_HandleTypeDef hspi1;

TIM_HandleTypeDef htim1;
TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart6;

/* USER CODE BEGIN PV */
uint8_t TX_ADDRESS[3] = {0xb3,0xb4,0x01};
uint8_t mesg[6];

uint32_t value = 55;

uint8_t button_state;


//uint8_t xValue_hight;
//uint8_t xValue_low;
//uint8_t yValue_hight;
//uint8_t yValue_low;

uint16_t xValue;
uint16_t yValue;


char buffer[50];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM2_Init(void);
static void MX_SPI1_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM1_Init(void);
static void MX_USART6_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void set_direction_motor_speed(int16_t speed_val) {
    if (speed_val > 0) {
        // Рух вперед
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, speed_val);
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 0);
    } else if (speed_val < 0) {
        // Рух назад
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 0);
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, -speed_val); // Знак мінус для швидкості
    } else {
        // Стоп
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 0);
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 0);
    }
}

/**
  * @brief  Керування двигуном розвороту (TIM1, канали 1, 2)
  * @param  speed_val: значення швидкості від -999 (ліворуч) до 999 (праворуч)
  */
void set_rotation_motor_speed(int16_t speed_val) {
    if (speed_val > 0) {
        // Поворот праворуч
        __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, speed_val);
        __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 0);
    } else if (speed_val < 0) {
        // Поворот ліворуч
        __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
        __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, -speed_val);
    } else {
        // Стоп
        __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
        __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 0);
    }
}


uint16_t combineBytesToUint16(uint8_t high_byte, uint8_t low_byte) {
    // Зсуваємо старший байт на 8 біт вліво і об'єднуємо з молодшим байтом за допомогою OR
    return (uint16_t)(high_byte << 8) | low_byte;
}



void NRF24_WriteReg(uint8_t addr, uint8_t data)
{
	uint8_t cmd = addr|0x20;
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
	HAL_SPI_Transmit(&hspi1, &cmd, 1, 1000);
	HAL_SPI_Transmit(&hspi1, &data, 1, 1000);
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
}

void NRF24_WriteReg_Arr(uint8_t addr, uint8_t *array, uint8_t bytes )
{
	uint8_t cmd = addr|0x20;
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
	HAL_SPI_Transmit(&hspi1, &cmd, 1, 1000);
	HAL_SPI_Transmit(&hspi1, array, bytes, 1000);
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
}
void NRF24_FlushRX(void)
{
	uint8_t flrx = 0xE2;
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
	HAL_SPI_Transmit(&hspi1, &flrx, 1, 1000);
	HAL_Delay(1);
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
}
//прийом даних


 void NRF24_WriteReg_Buf(uint8_t cmd, uint8_t *pBuf, uint8_t bytes )
{

	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
	HAL_SPI_Transmit(&hspi1, &cmd, 1, 1000);
	HAL_SPI_Transmit(&hspi1, pBuf, bytes, 1000);
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
}


void NRF24_Ini(void)
{
    NRF24_WriteReg(0x00, 0x00);
    HAL_Delay(1);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_RESET);
//прийом даних
    NRF24_WriteReg(0x01, 0x01); // EN_AA = Pipe0 auto-ack
    NRF24_WriteReg(0x1C, 0x01); // Enable dynamic payload
    //двосторонній обмін
    NRF24_WriteReg(0x1D, 0x07);  // FEATURE: EN_DYN_ACK | EN_ACK_PAY | EN_DPL
    NRF24_WriteReg(0x1C, 0x01);  // DYNPD: enable dynamic payload on Pipe0



    NRF24_WriteReg(0x02, 0x01); // Enable Pipe0
    NRF24_WriteReg(0x03, 0x01); // Address width = 3 bytes
    NRF24_WriteReg(0x04, 0x00); // Retransmit off
    NRF24_WriteReg(0x05, 76);   // Channel must match TX
    NRF24_WriteReg(0x06, 0x06); // Data rate, TX power

    NRF24_WriteReg_Arr(0x0A, TX_ADDRESS, 3); // RX_ADDR_P0 (must match TX)
    NRF24_WriteReg(0x11, 6);  // RX_PW_P0 = 4 bytes
    NRF24_WriteReg(0x00, 0x0B); // PWR_UP=1, PRIM_RX=1
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_SET); // CE high (постійно у RX)
}

void NRF24_Receive (uint8_t cmd, uint8_t *pBuf, uint8_t bytes)
{
	NRF24_WriteReg(0x00, 0x03);
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_SET);
	HAL_Delay(1);
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
	HAL_SPI_Transmit(&hspi1, &cmd, 1, 1000);
	HAL_SPI_Receive(&hspi1, pBuf, bytes, 1000);
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
//	NRF24_FlushRX();
}


// Function to set servo angle


void NRF24_WritePayloadAck(uint8_t pipe, uint8_t *pBuf, uint8_t bytes)
{
    uint8_t cmd = 0xA8 | (pipe & 0x07);  // W_ACK_PAYLOAD + номер pipe (0–5)

    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET); // CSN low
    HAL_SPI_Transmit(&hspi1, &cmd, 1, 1000);
    HAL_SPI_Transmit(&hspi1, pBuf, bytes, 1000);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);   // CSN high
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
  MX_TIM2_Init();
  MX_SPI1_Init();
  MX_I2C1_Init();
  MX_TIM1_Init();
  MX_USART6_UART_Init();
  /* USER CODE BEGIN 2 */
  NRF24_Ini();

  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);

  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);

  uint32_t last_nrf_check_time = 0;
  const uint32_t nrf_check_interval = 10; // Перевіряємо NRF кожні 10 мс
  const uint32_t led_interval = 100; // Інтервал для світлодіода

  // Поточний стан світлодіода (щоб він не миготів постійно)
  int last_led_state = -1;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  uint16_t xValue = 2048; // Початкове значення
  uint16_t yValue = 2048;
  uint8_t button_state = 0;

  uint8_t speed_forward = 0;
  uint8_t speed_backward = 0;
  uint8_t speed_right = 0;
  uint8_t speed_left = 0;
  uint8_t retransmit_count = 0;
  set_direction_motor_speed(0);
  set_rotation_motor_speed(0);


  while (1)
  {
      // Неблокуюча перевірка нових даних з NRF24L01
      if (HAL_GetTick() - last_nrf_check_time >= nrf_check_interval)
      {
          last_nrf_check_time = HAL_GetTick();

          uint8_t status;
          uint8_t nop = 0xFF;
          uint8_t mesg[6];

          // Читаємо STATUS
          HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
          HAL_SPI_TransmitReceive(&hspi1, &nop, &status, 1, 1000);
          HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);

          // Якщо прийшли нові дані (RX_DR = біт 6)
          if (status & (1 << 6))
          {
              uint8_t rx_cmd = 0x61; // R_RX_PAYLOAD

              HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
              HAL_SPI_Transmit(&hspi1, &rx_cmd, 1, 1000);
              HAL_SPI_Receive(&hspi1, mesg, 6, 1000);
              HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);

              NRF24_WriteReg(0x07, (1 << 6));

              if (status & (1 << 4))
              {
                  NRF24_FlushRX();
              }

              speed_forward = mesg[0];
              speed_backward = mesg[1];
              speed_right = mesg[2];
              speed_left = mesg[3];
              button_state = mesg[4];
              retransmit_count = mesg[5]; // Зчитуємо кількість ретрансляцій

          }
          char debug_buffer[100];
                int len = snprintf(debug_buffer, sizeof(debug_buffer), "F:%hhu, B:%hhu, R:%hhu, L:%hhu, BTN:%hhu, RETR:%hhu\r\n",
                                   speed_forward, speed_backward, speed_right, speed_left, button_state, retransmit_count);
                HAL_UART_Transmit(&huart6, (uint8_t*)debug_buffer, len, HAL_MAX_DELAY);

//                    // Визначаємо швидкість для осі Y (вперед/назад)
//                    // Використовуємо -1000 для негативного значення, оскільки TIM_Period=999
//                    int16_t forward_speed = 0;
//                    if (speed_forward > 0) {
//                        forward_speed = (int16_t)((speed_forward * 999.0) / 255.0);
//                    } else if (speed_backward > 0) {
//                        forward_speed = -(int16_t)((speed_backward * 999.0) / 255.0);
//                    }
//
//                    // Визначаємо швидкість для осі X (вправо/вліво)
//                    int16_t rotation_speed = 0;
//                    if (speed_right > 0) {
//                        rotation_speed = (int16_t)((speed_right * 999.0) / 255.0);
//                    } else if (speed_left > 0) {
//                        rotation_speed = -(int16_t)((speed_left * 999.0) / 255.0);
//                    }
//
//                    if (button_state == 0) {
//                        // Якщо кнопка натиснута - гальмо (стан 0)
//                        set_direction_motor_speed(0);
//                        set_rotation_motor_speed(0);
//                        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET); // Вмикаємо LED для індикації гальма
//                    } else {
//                        // Якщо кнопка відпущена - керуємо двигунами
//                        set_direction_motor_speed(forward_speed);
//                        set_rotation_motor_speed(rotation_speed);
//                        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET); // Вимикаємо LED
//                    }

          int16_t target_forward_speed = 0;
            if (speed_forward > 0) {
                target_forward_speed = (int16_t)((speed_forward * 999.0) / 255.0);
            } else if (speed_backward > 0) {
                target_forward_speed = -(int16_t)((speed_backward * 999.0) / 255.0);
            }

            int16_t target_rotation_speed = 0;
            if (speed_right > 0) {
                target_rotation_speed = (int16_t)((speed_right * 999.0) / 255.0);
            } else if (speed_left > 0) {
                target_rotation_speed = -(int16_t)((speed_left * 999.0) / 255.0);
            }

            // --- ПЛАВНЕ ГАЛЬМУВАННЯ ТА ПРИСКОРЕННЯ ---

            // Обробка швидкості руху вперед/назад
            if (current_forward_speed < target_forward_speed) {
                current_forward_speed += FORWARD_ACCELERATION_STEP;
                if (current_forward_speed > target_forward_speed) {
                    current_forward_speed = target_forward_speed;
                }
            } else if (current_forward_speed > target_forward_speed) {
                current_forward_speed -= FORWARD_ACCELERATION_STEP;
                if (current_forward_speed < target_forward_speed) {
                    current_forward_speed = target_forward_speed;
                }
            }

            // Обробка швидкості повороту
            if (current_rotation_speed < target_rotation_speed) {
                current_rotation_speed += ROTATION_ACCELERATION_STEP;
                if (current_rotation_speed > target_rotation_speed) {
                    current_rotation_speed = target_rotation_speed;
                }
            } else if (current_rotation_speed > target_rotation_speed) {
                current_rotation_speed -= ROTATION_ACCELERATION_STEP;
                if (current_rotation_speed < target_rotation_speed) {
                    current_rotation_speed = target_rotation_speed;
                }
            }

            if (button_state == 0) {
                // Якщо кнопка натиснута - повне гальмування
                set_direction_motor_speed(0);
                set_rotation_motor_speed(0);
                current_forward_speed = 0; // Скидаємо поточні швидкості
                current_rotation_speed = 0;
                HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);
            } else {
                // Керуємо двигунами, використовуючи ПЛАВНІ ЗНАЧЕННЯ
                set_direction_motor_speed(current_forward_speed);
                set_rotation_motor_speed(current_rotation_speed);
                HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);
            }


          // --- ОБЧИСЛЮЄМО ШВИДКІСТЬ ОДИН РАЗ ---
//          int16_t x_normalized = (int16_t)xValue - 2048;
//          int16_t y_normalized = (int16_t)yValue - 2048;
//
//          float x_normalized_float = ((float)x_normalized) / 2048.0f;
//          float y_normalized_float = ((float)y_normalized) / 2048.0f;
//
//
//          float x_scaled = copysignf(powf(fabs(x_normalized_float), 2.5f), x_normalized_float);
//          float y_scaled = copysignf(powf(fabs(y_normalized_float), 1.8f), y_normalized_float);
//
//          int16_t target_forward_speed = (int16_t)(y_scaled * 999.0f);
//            int16_t target_rotation_speed = (int16_t)(x_scaled * 999.0f);
//
//
//          // --- ЛОГІКА КЕРУВАННЯ ТА ГАЛЬМУВАННЯ ---
//          if (button_state == 0) {
//              // Якщо кнопка натиснута - гальмо
//              set_direction_motor_speed(0);
//              set_rotation_motor_speed(0);
//              HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET); // Вмикаємо LED для індикації гальма
//          } else {
//              // Якщо кнопка відпущена - керуємо двигунами
//              set_direction_motor_speed(target_forward_speed);
//              set_rotation_motor_speed(target_rotation_speed);
//              HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET); // Вимикаємо LED
//          }
      }
  }


//  while (1)
//  {
//      // Неблокуюча перевірка нових даних з NRF24L01
//      if (HAL_GetTick() - last_nrf_check_time >= nrf_check_interval)
//      {
//          last_nrf_check_time = HAL_GetTick();
//
//          uint8_t status;
//          uint8_t nop = 0xFF;
//          uint8_t mesg[6];
//
//          // Читаємо STATUS
//          HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
//          HAL_SPI_TransmitReceive(&hspi1, &nop, &status, 1, 1000);
//          HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
//
//          // Якщо прийшли нові дані (RX_DR = біт 6)
//          if (status & (1 << 6))
//          {
//              uint8_t rx_cmd = 0x61; // R_RX_PAYLOAD
//
//              HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
//              HAL_SPI_Transmit(&hspi1, &rx_cmd, 1, 1000);
//              HAL_SPI_Receive(&hspi1, mesg, 6, 1000);
//              HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
//
//              // Скидаємо прапорець RX_DR
//              NRF24_WriteReg(0x07, (1 << 6));
//
//              // Якщо FIFO переповнився — очищаємо
//              if (status & (1 << 4)) // RX_FIFO_FULL
//              {
//                  NRF24_FlushRX();
//              }
//
//              // Обробка джойстика
//              xValue = combineBytesToUint16(mesg[1], mesg[2]);
//              yValue = combineBytesToUint16(mesg[3], mesg[4]);
//              button_state = mesg[5];
//          }
//
//          // Обчислюємо швидкість пропорційно до положення джойстика
//          float x_normalized_float = ((float)xValue - 2048.0f) / 2048.0f;
//            float y_normalized_float = ((float)yValue - 2048.0f) / 2048.0f;
//
//            // Застосовуємо експоненційну функцію для згладжування
//            // Використовуємо pow() для згладжування. Степінь 2.0 - 3.0 гарно підходить
//            // Перевіряємо знак, щоб зберегти напрямок руху
//            if (button_state == 0) {
//                       // Якщо кнопка натиснута, встановити швидкість обох двигунів на нуль
//                       set_direction_motor_speed(0);
//                       set_rotation_motor_speed(0);
//                   } else {
//                       // Якщо кнопка не натиснута, керувати як зазвичай
//                       float x_normaлlized_float = ((float)xValue - 2048.0f) / 2048.0f;
//                       float y_normalized_float = ((float)yValue - 2048.0f) / 2048.0f;
//
//                       float x_scaled = copysignf(powf(fabs(x_normalized_float), 2.3f), x_normalized_float);
//                       float y_scaled = copysignf(powf(fabs(y_normalized_float), 1.8f), y_normalized_float);
//
//                       int16_t forward_speed = (int16_t)(y_scaled * 999.0f);
//                       int16_t rotation_speed = (int16_t)(x_scaled * 999.0f);
//
//                       set_direction_motor_speed(forward_speed);
//                       set_rotation_motor_speed(rotation_speed);
//                   }
//
//          // Неблокуюча логіка для світлодіода (щоб не було "блимання")
//          if (button_state == 0)
//          {
//              HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);
//          }
//          else
//          {
//              HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);
//          }
//      }
//  }

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
//
//
//
//  }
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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 84;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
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
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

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
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_8;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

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
  htim1.Init.Prescaler = 83;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 999;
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
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
  sBreakDeadTimeConfig.DeadTime = 0;
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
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
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 83;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 999;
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
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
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
  * @brief USART6 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART6_UART_Init(void)
{

  /* USER CODE BEGIN USART6_Init 0 */

  /* USER CODE END USART6_Init 0 */

  /* USER CODE BEGIN USART6_Init 1 */

  /* USER CODE END USART6_Init 1 */
  huart6.Instance = USART6;
  huart6.Init.BaudRate = 115200;
  huart6.Init.WordLength = UART_WORDLENGTH_8B;
  huart6.Init.StopBits = UART_STOPBITS_1;
  huart6.Init.Parity = UART_PARITY_NONE;
  huart6.Init.Mode = UART_MODE_TX_RX;
  huart6.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart6.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart6) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART6_Init 2 */

  /* USER CODE END USART6_Init 2 */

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
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3|GPIO_PIN_4, GPIO_PIN_RESET);

  /*Configure GPIO pin : PC13 */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : PA0 */
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : PA3 PA4 */
  GPIO_InitStruct.Pin = GPIO_PIN_3|GPIO_PIN_4;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
//void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huar)
//{
//	HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
//}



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
