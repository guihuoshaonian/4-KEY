/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    : keyboard.c
  * @brief   : USB HID Keyboard driver implementation
  *
  *            Provides:
  *              - Keyboard_Init()            : reset the report buffer
  *              - Keyboard_PeriodicHandler() : poll the key edges from key.c
  *                                             and send keystrokes on press
  *              - Keyboard_Send()            : low-level 8-byte report send
  *
  *            Logical-key / keyboard-command mapping:
  *              KEY_COPY  -> Ctrl+C (copy)
  *              KEY_PASTE -> Ctrl+V (paste)
  *              KEY_F2    -> F2
  *              KEY_F1    -> F1
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "keyboard.h"
#include "key.h"
#include "usb_device.h"      /* hUsbDeviceFS */

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* USB device core handle (defined in usb_device.c). */
extern USBD_HandleTypeDef hUsbDeviceFS;

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* Minimum gap (in main-loop ticks, ~1 ms each) between the key-down and the
   key-release report, so the host reliably sees a distinct press event.
   The USB HID FS polling interval is 10 ms, so hold the key for >= 10 ms. */
#define KBD_RELEASE_DELAY_TICKS   10u

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

/* Current 8-byte HID keyboard report. */
static uint8_t s_report[KBD_REPORT_SIZE];

/* True while a key "tap" is in progress (down report already sent). */
static uint8_t s_tapActive;
static uint8_t s_releaseDelayCounter;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

static void SendEmptyReport(void);
static void DoKeyTap(uint8_t modifiers, uint8_t keycode);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/* USER CODE BEGIN 1 */

/**
  * @brief  Build the map from a KeyId_t to the corresponding keyboard
  *         (modifier, keycode) pair and trigger the keystroke.
  */
static void HandleKeyEvent(KeyId_t key)
{
  switch (key)
  {
    case KEY_COPY:
      DoKeyTap(KBD_MOD_LEFT_CTRL, KBD_USAGE_C);   /* Ctrl + C */
      break;
    case KEY_PASTE:
      DoKeyTap(KBD_MOD_LEFT_CTRL, KBD_USAGE_V);   /* Ctrl + V */
      break;
    case KEY_F2:
      DoKeyTap(0u, KBD_USAGE_F2);                 /* F2 */
      break;
    case KEY_F1:
      DoKeyTap(0u, KBD_USAGE_F1);                 /* F1 */
      break;
    default:
      break;
  }
}

/**
  * @brief  Send a single key "tap": key-down report, then an empty report
  *         to release after a short delay.
  */
static void DoKeyTap(uint8_t modifiers, uint8_t keycode)
{
  uint8_t i;

  /* Build the key-down report. */
  for (i = 0u; i < KBD_REPORT_SIZE; i++)
  {
    s_report[i] = 0u;
  }
  s_report[0] = modifiers;
  s_report[2] = keycode;            /* first key slot, index of key array */

  Keyboard_Send(modifiers, keycode);

  /* Schedule the release. */
  s_tapActive = 1u;
  s_releaseDelayCounter = KBD_RELEASE_DELAY_TICKS;
}

/**
  * @brief  Send an all-zero report to release every pressed key.
  */
static void SendEmptyReport(void)
{
  uint8_t i;
  for (i = 0u; i < KBD_REPORT_SIZE; i++)
  {
    s_report[i] = 0u;
  }
  USBD_HID_SendReport(&hUsbDeviceFS, s_report, KBD_REPORT_SIZE);
}

/* USER CODE END 1 */

/**
  * @brief  Initialize the keyboard driver.
  * @retval None
  */
void Keyboard_Init(void)
{
  uint8_t i;
  for (i = 0u; i < KBD_REPORT_SIZE; i++)
  {
    s_report[i] = 0u;
  }
  s_tapActive = 0u;
  s_releaseDelayCounter = 0u;
}

/**
  * @brief  Periodic handler. Call it from the main loop.
  *         Polls the key press edges and sends keystrokes; also completes
  *         pending key releases.
  * @retval None
  */
void Keyboard_PeriodicHandler(void)
{
  uint8_t i;

  /* Poll each key for a newly-confirmed press edge. */
  for (i = 0u; i < KEY_MAX; i++)
  {
    if (KEY_IsPressedEdge((KeyId_t)i))
    {
      HandleKeyEvent((KeyId_t)i);
    }
  }

  /* Complete a pending tap by releasing the key after the delay. */
  if (s_tapActive)
  {
    if (s_releaseDelayCounter > 0u)
    {
      s_releaseDelayCounter--;
    }
    else
    {
      SendEmptyReport();
      s_tapActive = 0u;
    }
  }
}

/**
  * @brief  Low-level report sender. Builds an 8-byte keyboard report and
  *         transmits it over USB.
  * @param  modifiers : modifier byte (bit0 = Left Ctrl, ...)
  * @param  keycode   : HID keyboard usage code of the main pressed key
  * @retval None
  */
void Keyboard_Send(uint8_t modifiers, uint8_t keycode)
{
  uint8_t i;
  for (i = 0u; i < KBD_REPORT_SIZE; i++)
  {
    s_report[i] = 0u;
  }
  s_report[0] = modifiers;
  s_report[2] = keycode;

  USBD_HID_SendReport(&hUsbDeviceFS, s_report, KBD_REPORT_SIZE);
}

/* USER CODE BEGIN 3 */

/* USER CODE END 3 */
