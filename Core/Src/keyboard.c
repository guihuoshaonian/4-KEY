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
  *
  *            Robust-report design
  *            --------------------
  *            USBD_HID_SendReport silently drops a new report if the previous
  *            one is still transmitting (HID_BUSY). To guarantee every key
  *            "tap" (key-down then key-release) reaches the host, this driver
  *            only submits a report when the USB HID class reports HID_IDLE.
  *            A pending buffer + state machine keeps down/release in order.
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

/* How long (main-loop ticks, ~1 ms each) to keep the key-down report in the
   endpoint so the host (polling every 10 ms) reads it at least once. */
#define KBD_HOLD_TICKS   15u

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

/* Current HID keyboard report buffer (kept valid until the next tap). */
static uint8_t s_report[KBD_REPORT_SIZE];

/* A report is waiting to be submitted to the USB stack. */
static uint8_t s_pendingValid;

/* The key-down report has already been submitted. */
static uint8_t s_downSubmitted;

/* A release report has been prepared (pending submission). */
static uint8_t s_releaseScheduled;

/* A key "tap" is in progress (down -> hold -> release). */
static uint8_t s_tapActive;

/* Counts down the hold time once the down report has been submitted. */
static uint8_t s_holdCounter;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

static void BuildReport(uint8_t modifiers, uint8_t keycode);
static void ScheduleTap(uint8_t modifiers, uint8_t keycode);
static uint8_t UsbIdle(void);
static void HandleKeyEvent(KeyId_t key);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/* USER CODE BEGIN 1 */

/**
  * @brief  Map a KeyId_t to the corresponding keyboard (modifier, keycode)
  *         pair and schedule the keystroke.
  */
static void HandleKeyEvent(KeyId_t key)
{
  switch (key)
  {
    case KEY_COPY:
      ScheduleTap(KBD_MOD_LEFT_CTRL, KBD_USAGE_C);   /* Ctrl + C */
      break;
    case KEY_PASTE:
      ScheduleTap(KBD_MOD_LEFT_CTRL, KBD_USAGE_V);   /* Ctrl + V */
      break;
    case KEY_F2:
      ScheduleTap(0u, KBD_USAGE_F2);                 /* F2 */
      break;
    case KEY_F1:
      ScheduleTap(0u, KBD_USAGE_F1);                 /* F1 */
      break;
    default:
      break;
  }
}

/**
  * @brief  Fill the report buffer with a given (modifier, keycode).
  */
static void BuildReport(uint8_t modifiers, uint8_t keycode)
{
  uint8_t i;
  for (i = 0u; i < KBD_REPORT_SIZE; i++)
  {
    s_report[i] = 0u;
  }
  s_report[0] = modifiers;
  s_report[2] = keycode;   /* first key slot */
}

/**
  * @brief  Schedule a new key "tap" (key-down then later key-release).
  */
static void ScheduleTap(uint8_t modifiers, uint8_t keycode)
{
  BuildReport(modifiers, keycode);   /* build the down report */
  s_pendingValid      = 1u;
  s_downSubmitted     = 0u;
  s_releaseScheduled  = 0u;
  s_tapActive         = 1u;
  s_holdCounter       = KBD_HOLD_TICKS;
}

/**
  * @brief  Return 1 when the USB HID class is idle and can accept a report.
  */
static uint8_t UsbIdle(void)
{
  USBD_HID_HandleTypeDef *hid = (USBD_HID_HandleTypeDef *)hUsbDeviceFS.pClassData;
  return (hid->state == HID_IDLE) ? 1u : 0u;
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
  s_pendingValid      = 0u;
  s_downSubmitted     = 0u;
  s_releaseScheduled  = 0u;
  s_tapActive         = 0u;
  s_holdCounter       = 0u;
}

/**
  * @brief  Periodic handler. Call it from the main loop.
  *         Polls the key press edges, then drives the report state machine.
  * @retval None
  */
void Keyboard_PeriodicHandler(void)
{
  uint8_t i;

  /* 1) Schedule a new tap when a key is freshly pressed (and no tap is running
        that could still be using the report buffer / endpoint). */
  if (s_tapActive == 0u)
  {
    for (i = 0u; i < KEY_MAX; i++)
    {
      if (KEY_IsPressedEdge((KeyId_t)i))
      {
        HandleKeyEvent((KeyId_t)i);
        break;   /* only one tap at a time */
      }
    }
  }

  /* 2) Submit the pending report once the USB stack is idle, so it is never
        dropped. */
  if (s_pendingValid && UsbIdle())
  {
    USBD_HID_SendReport(&hUsbDeviceFS, s_report, KBD_REPORT_SIZE);
    s_pendingValid = 0u;

    if (s_releaseScheduled)
    {
      /* The release report was just submitted: the tap is complete. */
      s_tapActive        = 0u;
      s_releaseScheduled = 0u;
    }
    else if (s_downSubmitted == 0u)
    {
      /* The down report was just submitted: start the hold timer. */
      s_downSubmitted = 1u;
    }
  }

  /* 3) Once the down report is in the pipe, count down the hold time and then
        prepare (but do not yet send) the release report. */
  if (s_tapActive && s_downSubmitted && (s_releaseScheduled == 0u))
  {
    if (s_holdCounter > 0u)
    {
      s_holdCounter--;
    }
    else
    {
      /* Build an all-zero (release) report and mark it pending. */
      uint8_t j;
      for (j = 0u; j < KBD_REPORT_SIZE; j++)
      {
        s_report[j] = 0u;
      }
      s_pendingValid     = 1u;
      s_releaseScheduled = 1u;
    }
  }
}

/**
  * @brief  Low-level report helper: builds an 8-byte keyboard report with the
  *         given (modifier, keycode) and submits it to the USB host.
  *
  * @note   It does not manage the key tap (down/release) state; those are
  *         handled by Keyboard_PeriodicHandler(). This routine is provided
  *         for one-shot, callers-managed report submission.
  * @param  modifiers : modifier byte (bit0 = Left Ctrl, ...)
  * @param  keycode   : HID keyboard usage code of the main pressed key
  * @retval None
  */
void Keyboard_Send(uint8_t modifiers, uint8_t keycode)
{
  BuildReport(modifiers, keycode);

  /* Only submit when the USB stack is idle, to avoid dropping the report. */
  if (UsbIdle())
  {
    USBD_HID_SendReport(&hUsbDeviceFS, s_report, KBD_REPORT_SIZE);
  }
}

/* USER CODE BEGIN 3 */

/* USER CODE END 3 */
