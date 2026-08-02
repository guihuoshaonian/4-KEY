/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    : keyboard.h
  * @brief   : USB HID Keyboard driver
  *
  *            Sends HID keyboard reports over the USB HID class.
  *
  *            Mapping (from key detection in key.c):
  *              KEY_COPY  (PA5) -> Ctrl+C  (copy)
  *              KEY_PASTE (PA6) -> Ctrl+V  (paste)
  *              KEY_F2    (PA7) -> F2
  *              KEY_F1    (PB0) -> F1
  *
  *            A KeyEvent (press edge) triggers a full key "tap":
  *            it sends the key-down report followed by an empty (release)
  *            report, exactly once.
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef __KEYBOARD_H
#define __KEYBOARD_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"
#include "usbd_hid.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* Size of the HID keyboard input report (boot keyboard report):
   1 modifier byte + 1 reserved byte + 6 key-code bytes. */
#define KBD_REPORT_SIZE       8u

/* Keyboard HID usage codes for the used keys. */
#define KBD_USAGE_LEFT_CTRL   0xE0u
#define KBD_USAGE_C           0x06u    /* key 'C'     */
#define KBD_USAGE_V           0x19u    /* key 'V'     */
#define KBD_USAGE_F1          0x3Au
#define KBD_USAGE_F2          0x3Bu

/* Modifier bit (byte 0) for Left Ctrl. */
#define KBD_MOD_LEFT_CTRL     0x01u

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
/* USER CODE BEGIN EFP */

void Keyboard_Init(void);
void Keyboard_PeriodicHandler(void);   /* call from the main loop */

/* Low-level send: queues a full 8-byte keyboard report to the USB host. */
void Keyboard_Send(uint8_t modifiers, uint8_t keycode);

/* USER CODE END EFP */

#ifdef __cplusplus
}
#endif

#endif /* __KEYBOARD_H */
