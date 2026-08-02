/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    : key.h
  * @brief   : Key (button) detection driver header
  *
  *            Detects 4 input buttons (active-LOW) with the following
  *            logical-key / physical-pin mapping:
  *              KEY_COPY  -> PB0
  *              KEY_PASTE -> PA7
  *              KEY_F2    -> PA6
  *              KEY_F1    -> PA5
  *
  *            Buttons are active-LOW (pressed reads 0 on the pin).
  *
  *            Scanning is performed inside the SysTick (1 ms) interrupt.
  *            A key press is only confirmed after it is continuously
  *            detected for KEY_DEBOUNCE_MS (10 ms).
  *
  *            Keys are mutually exclusive: only one key can be "active".
  *            Priority: Copy > Paste > F2 > F1 (highest wins).
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef __KEY_H
#define __KEY_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/**
  * @brief  Logical key identifiers, listed by priority
  *         (lowest value = highest priority).
  */
typedef enum
{
  KEY_COPY  = 0,    /* PB0 -> Copy  (highest priority) */
  KEY_PASTE,        /* PA7 -> Paste */
  KEY_F2,           /* PA6 -> F2 */
  KEY_F1,           /* PA5 -> F1    (lowest priority) */
  KEY_MAX
} KeyId_t;

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* Key pin mapping (pins already configured as input pull-up in MX_GPIO_Init).
   Logical-key <-> physical-pin mapping:
     KEY_COPY  -> PB0
     KEY_PASTE -> PA7
     KEY_F2    -> PA6
     KEY_F1    -> PA5  */
#define KEY_COPY_PORT   GPIOB
#define KEY_COPY_PIN    GPIO_PIN_0

#define KEY_PASTE_PORT  GPIOA
#define KEY_PASTE_PIN   GPIO_PIN_7

#define KEY_F2_PORT     GPIOA
#define KEY_F2_PIN      GPIO_PIN_6

#define KEY_F1_PORT     GPIOA
#define KEY_F1_PIN      GPIO_PIN_5

/* Debounce time: a press is confirmed only when held for this many ms
   continuously. SysTick fires every 1 ms, so this equals the scan count. */
#define KEY_DEBOUNCE_MS 10

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
/* USER CODE BEGIN EFP */

void    KEY_Init(void);                       /* Init key table / state        */
void    KEY_Scan(void);                       /* Called from SysTick (1 ms)    */

uint8_t KEY_GetLevel(KeyId_t key);            /* Current debounced level (1=pressed) */
uint8_t KEY_IsPressed(KeyId_t key);           /* 1 if currently pressed         */

/* Edge detection: call at main-loop rate, returns 1 exactly once when the
   corresponding event has just happened (after debounce confirmed). */
uint8_t KEY_IsPressedEdge(KeyId_t key);       /* 1 once on a newly-confirmed press  */
uint8_t KEY_IsReleasedEdge(KeyId_t key);      /* 1 once on a newly-confirmed release */
/* USER CODE END EFP */

#ifdef __cplusplus
}
#endif

#endif /* __KEY_H */

