#ifndef LV_CONF_H
#define LV_CONF_H

/* Shared by the STM32F429 firmware build and the PC simulator build.
 * Unlisted options fall back to the defaults in lv_conf_internal.h. */

#if defined(LV_USE_SIMULATOR) && LV_USE_SIMULATOR
    #define LV_USE_SDL 1
    #define LV_SDL_INCLUDE_PATH "SDL.h"
    #define LV_SDL_BACKEND LV_SDL_BACKEND_SW
    #define LV_SDL_RENDER_MODE LV_DISPLAY_RENDER_MODE_DIRECT
    #define LV_SDL_BUF_COUNT 1
    #define LV_SDL_ACCELERATED 0
    #define LV_SDL_FULLSCREEN 0
    #define LV_SDL_DIRECT_EXIT 1
    #define LV_USE_DRAW_DMA2D 0
#else
    #define LV_USE_SDL 0
    #define LV_ASSERT_HANDLER do { extern void fault_raise(unsigned, unsigned); fault_raise(4, __LINE__); } while (0);
    #define LV_USE_DRAW_DMA2D 1
    #define LV_DRAW_DMA2D_HAL_INCLUDE "stm32f4xx_hal.h"
    #define LV_USE_DRAW_DMA2D_INTERRUPT 0
#endif

#define LV_COLOR_FORMAT_DEFAULT LV_COLOR_FORMAT_RGB565
#define LV_MEM_SIZE 65536
#define LV_USE_OS LV_OS_NONE
#define LV_DEF_REFR_PERIOD 16

#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_24 1
#define LV_FONT_MONTSERRAT_32 1
#define LV_FONT_MONTSERRAT_48 1
#define LV_FONT_DEFAULT LV_FONT_DEFAULT_MONTSERRAT_14

#define LV_USE_LOG 0
#define LV_USE_PERF_MONITOR 0
#define LV_USE_MEM_MONITOR 0

#endif /*LV_CONF_H*/
