#include <stdio.h>
#include "main.h"
#include "cmsis_os.h"
#include "app.h"
#include "clock_config.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "bsp_uart1.h"
#include "bsp_sdram.h"
#include "bsp_lcd_display.h"
#include "bsp_lcd_draw.h"
#include "bsp_lcd_touch.h"
#include "bsp_lvgl.h"
#include "ui.h"
#include "lvgl.h"

static uint8_t touch_ready;

static void App_SetRgbLed(uint8_t red, uint8_t green, uint8_t blue)
{
    HAL_GPIO_WritePin(LED1_GPIO_PORT, LED1_PIN, red ? GPIO_PIN_RESET : GPIO_PIN_SET);
    HAL_GPIO_WritePin(LED2_GPIO_PORT, LED2_PIN, green ? GPIO_PIN_RESET : GPIO_PIN_SET);
    HAL_GPIO_WritePin(LED3_GPIO_PORT, LED3_PIN, blue ? GPIO_PIN_RESET : GPIO_PIN_SET);
    printf("[LED] RGB %u%u%u\r\n", red ? 1U : 0U, green ? 1U : 0U, blue ? 1U : 0U);
}

static void App_ToggleLed(void)
{
    LED1_TOGGLE;
    uint8_t on = (HAL_GPIO_ReadPin(LED1_GPIO_PORT, LED1_PIN) == GPIO_PIN_RESET) ? 1 : 0;
    UI_SetLedState(on);
    printf("[LED] RED LED %s\r\n", on ? "ON" : "OFF");
}

void App_Init(void)
{
    SystemClock_168M_Config();
    LED_GPIO_Config();
    Key_GPIO_Config();
    UART1_Config();

    printf("\r\n[APP] STM32F429 V1 boot\r\n");

    SDRAM_Config();
    LCD_Draw_Config();

    touch_ready = (LCD_Touch_Config() == 0) ? 1 : 0;

    BSP_LVGL_Init(touch_ready);
    UI_SetRgbLedCallback(App_SetRgbLed);
    UI_SetLedState((HAL_GPIO_ReadPin(LED1_GPIO_PORT, LED1_PIN) == GPIO_PIN_RESET) ? 1 : 0);

    printf("[APP] init done, LVGL %d.%d.%d, touch %s\r\n",
           LVGL_VERSION_MAJOR, LVGL_VERSION_MINOR, LVGL_VERSION_PATCH,
           touch_ready ? "ready" : "not detected");
}

void App_TaskStep(void)
{
    static uint8_t key_cnt = 0;
    static uint8_t key_latched = 0;

    if (HAL_GPIO_ReadPin(KEY1_GPIO_PORT, KEY1_PIN) == KEY_DOWN_LEVIEL)
    {
        if (key_cnt < 3)
        {
            key_cnt++;
        }
        if (key_cnt == 3 && !key_latched)
        {
            key_latched = 1;
            printf("[KEY] K1 pressed\r\n");
            App_ToggleLed();
        }
    }
    else
    {
        key_cnt = 0;
        key_latched = 0;
    }
}

void StartAppTask(void *argument)
{
    (void)argument;
    for (;;)
    {
        App_TaskStep();
        BSP_LVGL_Handler();
        osDelay(10);
    }
}
