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

static uint8_t touch_ready;

void App_Init(void)
{
    SystemClock_168M_Config();
    LED_GPIO_Config();
    Key_GPIO_Config();
    UART1_Config();

    printf("\r\n[APP] STM32F429 V1 boot\r\n");

    SDRAM_Config();
    LCD_Draw_Config();

    Lcd_Display_String(20, 20, 760, 48, 24, "STM32F429 V1 Display OK", LCD_COLOR_WHITE);
    Lcd_Display_String(20, 68, 760, 48, 24, "UART1 PA9/PA10 115200", LCD_COLOR_WHITE);
    Lcd_Display_String(20, 116, 760, 48, 24, "K1 toggles RED LED", LCD_COLOR_WHITE);

    touch_ready = (LCD_Touch_Config() == 0) ? 1 : 0;
    printf("[APP] init done, touch %s\r\n", touch_ready ? "ready" : "not detected");
}

void App_TaskStep(void)
{
    static uint8_t key_cnt = 0;
    static uint8_t key_latched = 0;
    static uint8_t touch_down = 0;
    static uint16_t last_x = 0, last_y = 0;

    if (HAL_GPIO_ReadPin(KEY1_GPIO_PORT, KEY1_PIN) == KEY_DOWN_LEVIEL)
    {
        if (key_cnt < 3)
        {
            key_cnt++;
        }
        if (key_cnt == 3 && !key_latched)
        {
            key_latched = 1;
            LED1_TOGGLE;
            printf("[KEY] K1 -> RED LED %s\r\n",
                   (HAL_GPIO_ReadPin(LED1_GPIO_PORT, LED1_PIN) == GPIO_PIN_RESET) ? "ON" : "OFF");
        }
    }
    else
    {
        key_cnt = 0;
        key_latched = 0;
    }

    if (touch_ready)
    {
        Touch_Point_t points[10];
        int8_t num = 0;

        if (LCD_Touch_Get_Points_Data(points, &num) == 0 && num > 0)
        {
            if (!touch_down || points[0].x != last_x || points[0].y != last_y)
            {
                touch_down = 1;
                last_x = points[0].x;
                last_y = points[0].y;
                printf("[TOUCH] num=%d x=%u y=%u\r\n", num, last_x, last_y);
            }
        }
        else if (touch_down)
        {
            touch_down = 0;
            printf("[TOUCH] released\r\n");
        }
    }
}

void StartAppTask(void *argument)
{
    (void)argument;
    for (;;)
    {
        App_TaskStep();
        osDelay(10);
    }
}
