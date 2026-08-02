/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    : key.c
  * @brief   : Key (button) detection driver implementation
  *
  *            - Reads 4 buttons (active-LOW):
  *                KEY_COPY  -> PB0
  *                KEY_PASTE -> PA7
  *                KEY_F2    -> PA6
  *                KEY_F1    -> PA5
  *            - KEY_Scan() must be called from the SysTick interrupt (1 ms).
  *            - Debounce: a press is confirmed only after being continuously
  *              held for KEY_DEBOUNCE_MS (10 ms).
  *            - Keys are mutually exclusive with fixed priority:
  *                Copy > Paste > F2 > F1 (lowest KeyId = highest priority).
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "key.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/**
  * @brief  Per-key scanner state.
  */
typedef struct
{
  GPIO_TypeDef *port;   /* GPIO port            */
  uint16_t      pin;    /* GPIO pin             */
  uint8_t       stable; /* Debounced level: 1 = pressed */
  uint8_t       cnt;    /* Debounce counter     */
  uint8_t       raw;    /* Last raw read level (1 = pressed) */
  uint8_t       pressEdge;   /* Pending press-edge flag    */
  uint8_t       releaseEdge; /* Pending release-edge flag  */
} _KeyState_t;

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

static _KeyState_t s_keys[KEY_MAX];

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/* USER CODE BEGIN 1 */

/*
 * ---------------------------------------------------------------------------
 * KEY table built in KEY_Init(). Order must match KeyId_t priority order.
 * ---------------------------------------------------------------------------
 */
static void KEY_BuildTable(void)
{
  const GPIO_TypeDef *ports[KEY_MAX] = { KEY_COPY_PORT, KEY_PASTE_PORT,
                                         KEY_F2_PORT,   KEY_F1_PORT };
  const uint16_t      pins[KEY_MAX]  = { KEY_COPY_PIN,  KEY_PASTE_PIN,
                                         KEY_F2_PIN,    KEY_F1_PIN };

  for (KeyId_t k = 0; k < KEY_MAX; k++)
  {
    s_keys[k].port        = (GPIO_TypeDef *)ports[k];
    s_keys[k].pin         = pins[k];
    s_keys[k].stable      = 0u;   /* default: released */
    s_keys[k].cnt         = 0u;
    s_keys[k].raw         = 0u;
    s_keys[k].pressEdge   = 0u;
    s_keys[k].releaseEdge = 0u;
  }
}

/* USER CODE END 1 */

/**
  * @brief  Initialize the key driver. Must be called once before use.
  * @retval None
  */
void KEY_Init(void)
{
  /* USER CODE BEGIN KEY_Init_0 */

  /* USER CODE END KEY_Init_0 */

  KEY_BuildTable();

  /* USER CODE BEGIN KEY_Init_1 */

  /* USER CODE END KEY_Init_1 */
}

/**
  * @brief  Scan all keys (call from SysTick interrupt, 1 ms period).
  *         Implements per-key debounce plus global mutual-exclusion priority.
  * @retval None
  */
void KEY_Scan(void)
{
  uint8_t  rawActive[KEY_MAX];
  uint8_t  i;
  uint8_t  highestIdx = KEY_MAX;   /* currently detected pressed key (none) */

  /* --------------------------------------------------------------------- */
  /* 1) Read the raw level of every key (active-LOW).                       */
  /* --------------------------------------------------------------------- */
  for (i = 0u; i < KEY_MAX; i++)
  {
    rawActive[i] = (HAL_GPIO_ReadPin(s_keys[i].port, s_keys[i].pin) ==
                    GPIO_PIN_RESET) ? 1u : 0u;
  }

  /* --------------------------------------------------------------------- */
  /* 2) Mutual exclusion: only the highest-priority pressed key is kept.    */
  /*    Because KeyId order == priority order, the lowest index that is     */
  /*    pressed wins.                                                       */
  /* --------------------------------------------------------------------- */
  //扫描没有按键冲突结论，而是以检测到最高优先级的为准
  for (i = 0u; i < KEY_MAX; i++)
  {
    if (rawActive[i] == 1u)
    {
      highestIdx = i;
      break;
    }
  }

  /* --------------------------------------------------------------------- */
  /* 3) Per-key debounce against the mutually-exclusive result.             */
  /*    Update the active counters / stable state and flags.                */
  /* --------------------------------------------------------------------- */
  for (i = 0u; i < KEY_MAX; i++)
  {
    uint8_t wantPressed = (i == highestIdx) ? 1u : 0u;

    if (wantPressed != s_keys[i].raw)
    {
      /* A change in logic level: reset the debounce counter. */
      s_keys[i].raw = wantPressed;
      s_keys[i].cnt = 0u;
    }
    else
    {
      if (s_keys[i].cnt < KEY_DEBOUNCE_MS)
      {
        s_keys[i].cnt++;   /* keep counting only up to the debounce window */
      }
      else
      {
        /* Debounce window elapsed while the level stayed the same. */
        if (s_keys[i].stable != s_keys[i].raw)
        {
          s_keys[i].stable = s_keys[i].raw;
          if (s_keys[i].stable == 1u)
          {
            s_keys[i].pressEdge = 1u;    /* newly-confirmed press  */
          }
          else
          {
            s_keys[i].releaseEdge = 1u;  /* newly-confirmed release */
          }
        }
      }
    }
  }
}

/**
  * @brief  Return the debounced level of a key (1 = pressed).
  * @param  key: KeyId_t
  * @retval 0 or 1
  */
uint8_t KEY_GetLevel(KeyId_t key)
{
  if (key >= KEY_MAX)
  {
    return 0u;
  }
  return s_keys[key].stable;
}

/**
  * @brief  Return the pressed state of a key (1 = pressed).
  * @param  key: KeyId_t
  * @retval 0 or 1
  */
uint8_t KEY_IsPressed(KeyId_t key)
{
  return KEY_GetLevel(key);
}

/**
  * @brief  Return-and-clear the press-edge flag.
  *         Call from the main loop; returns 1 exactly once per confirmed press.
  * @param  key: KeyId_t
  * @retval 0 or 1
  */
uint8_t KEY_IsPressedEdge(KeyId_t key)
{
  uint8_t flag;
  if (key >= KEY_MAX)
  {
    return 0u;
  }
  flag = s_keys[key].pressEdge;
  s_keys[key].pressEdge = 0u;
  return flag;
}

/**
  * @brief  Return-and-clear the release-edge flag.
  *         Call from the main loop; returns 1 exactly once per confirmed release.
  * @param  key: KeyId_t
  * @retval 0 or 1
  */
uint8_t KEY_IsReleasedEdge(KeyId_t key)
{
  uint8_t flag;
  if (key >= KEY_MAX)
  {
    return 0u;
  }
  flag = s_keys[key].releaseEdge;
  s_keys[key].releaseEdge = 0u;
  return flag;
}

/* USER CODE BEGIN 3 */

/* USER CODE END 3 */
