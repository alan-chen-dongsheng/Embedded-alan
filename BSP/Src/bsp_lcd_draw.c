/**
  ******************************************************************************
  * @file    bsp_lcd_draw.c
  * @author  embedfire
  * @brief   
  ******************************************************************************
  * @attention
  *
  ******************************************************************************
  */

#include <stdio.h>
#include "bsp_lcd_display.h"
#include "screen.h"
#include "bsp_lcd_draw.h"
#include "font.h"

DMA2D_HandleTypeDef  Dma2d_Handler;


uint8_t LCD_Draw_Config(void)
{     
    uint8_t ret = 0;
    //选择屏幕类型   
    Screen_Set_Item(rgb_800_480_5inch_1);
         
    LCD_Display_Init();
    LCD_Display_Pin_Init();        
       
    Test_Fill_Full_Color(LCD_COLOR_BLUE);
   
    LCD_Display_BL_ENABLE(1); 
    
    return ret;
}


void Test_Fill_Full_Color(uint32_t color)
{  

    uint8_t* p_addr = (uint8_t*)LCD_Get_Layer0_FrameBuffer();
    uint16_t width = LCD_Get_Layer0_Width();
    uint16_t height = LCD_Get_Layer0_Height();
    
    // 1. 动态计算每个像素的字节数 (BPP)
    uint32_t bytes_per_pixel = 0;
    switch (USB_PIXEL_FORMAT) {
        case LTDC_PIXEL_FORMAT_ARGB8888: bytes_per_pixel = 4; break;
        case LTDC_PIXEL_FORMAT_RGB888:   bytes_per_pixel = 3; break;
        case LTDC_PIXEL_FORMAT_RGB565: 
        case LTDC_PIXEL_FORMAT_ARGB1555: 
        case LTDC_PIXEL_FORMAT_ARGB4444: 
        case LTDC_PIXEL_FORMAT_AL88:     bytes_per_pixel = 2; break;
        case LTDC_PIXEL_FORMAT_L8: 
        case LTDC_PIXEL_FORMAT_AL44:     bytes_per_pixel = 1; break;
        default:                 bytes_per_pixel = 2; break; // 默认兜底
    }

    // 2. 获取显存的行跨度（Stride），即一行像素实际占用的字节数
    uint32_t stride = width * bytes_per_pixel;

    // 提取原始的8位 R, G, B, A 分量，供后续各格式复用
    uint8_t a = (color >> 24) & 0xFF;
    uint8_t r = (color >> 16) & 0xFF;
    uint8_t g = (color >> 8) & 0xFF;
    uint8_t b = color & 0xFF;

    switch (USB_PIXEL_FORMAT)
    {
        case LTDC_PIXEL_FORMAT_ARGB8888:
        {
            /* ARGB8888: 每个像素4字节 */
            for (int y = 0; y < height; y++)
            {
                uint32_t* row_addr = (uint32_t*)(p_addr + y * stride);
                for (int x = 0; x < width; x++)
                {
                    row_addr[x] = color; // 直接写入32位颜色
                }
            }
            break;
        }
        
        case LTDC_PIXEL_FORMAT_RGB888:
        {
            /* RGB888: 每个像素3字节 (BGR顺序) */
            for (int y = 0; y < height; y++)
            {
                uint8_t* row_addr = p_addr + y * stride;
                for (int x = 0; x < width; x++)
                {
                    // 计算当前像素在显存中的起始地址
                    uint8_t* pixel_addr = row_addr + x * 3;
                    
                    // 逐字节直接赋值，替代 memcpy
                    pixel_addr[0] = b; // Blue
                    pixel_addr[1] = g; // Green
                    pixel_addr[2] = r; // Red
                }
            }
            break;
        }

        case LTDC_PIXEL_FORMAT_RGB565:
        {
            /* RGB565: 每个像素2字节 (R:5 G:6 B:5) */
            uint16_t color_565 = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
            
            for (int y = 0; y < height; y++)
            {
                uint16_t* row_addr = (uint16_t*)(p_addr + y * stride);
                for (int x = 0; x < width; x++)
                {
                    row_addr[x] = color_565;
                }
            }
            break;
        }

        case LTDC_PIXEL_FORMAT_ARGB1555:
        {
            /* ARGB1555: 每个像素2字节 (A:1 R:5 G:5 B:5) */
            uint16_t a1 = (a >= 128) ? 1 : 0;
            uint16_t color_1555 = (a1 << 15) | ((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3);
            
            for (int y = 0; y < height; y++)
            {
                uint16_t* row_addr = (uint16_t*)(p_addr + y * stride);
                for (int x = 0; x < width; x++)
                {
                    row_addr[x] = color_1555;
                }
            }
            break;
        }

        case LTDC_PIXEL_FORMAT_ARGB4444:
        {
            /* ARGB4444: 每个像素2字节 (A:4 R:4 G:4 B:4) */
            uint16_t color_4444 = ((a >> 4) << 12) | ((r >> 4) << 8) | ((g >> 4) << 4) | (b >> 4);
            
            for (int y = 0; y < height; y++)
            {
                uint16_t* row_addr = (uint16_t*)(p_addr + y * stride);
                for (int x = 0; x < width; x++)
                {
                    row_addr[x] = color_4444;
                }
            }
            break;
        }

        case LTDC_PIXEL_FORMAT_AL88:
        {
            /* AL88: 每个像素2字节 (Alpha:8 Luminance:8) */
            uint16_t al88_color = (a << 8) | b; // 高8位为Alpha，低8位为亮度
            
            for (int y = 0; y < height; y++)
            {
                uint16_t* row_addr = (uint16_t*)(p_addr + y * stride);
                for (int x = 0; x < width; x++)
                {
                    row_addr[x] = al88_color;
                }
            }
            break;
        }

        case LTDC_PIXEL_FORMAT_AL44:
        {
            /* AL44: 每个像素1字节 (Alpha:4 Luminance:4) */
            uint8_t al44_color = ((a >> 4) << 4) | (b >> 4); // 高4位为Alpha，低4位为亮度
            
            for (int y = 0; y < height; y++)
            {
                uint8_t* row_addr = p_addr + y * stride;
                for (int x = 0; x < width; x++)
                {
                    row_addr[x] = al44_color;
                }
            }
            break;
        }

        case LTDC_PIXEL_FORMAT_L8:
        {
            /* L8: 每个像素1字节 (Luminance/索引:8) */
            uint8_t l8_color = b; // 直接使用蓝色通道或低8位作为灰度/索引值
            
            for (int y = 0; y < height; y++)
            {
                uint8_t* row_addr = p_addr + y * stride;
                for (int x = 0; x < width; x++)
                {
                    row_addr[x] = l8_color;
                }
            }
            break;
        }

        default:
            break;
    }
}

//只支持五种格式：ARGB8888、RGB888、RGB565、ARGB1555、ARGB4444
void DMA2D_Fill_Full_Color(uint32_t color)
{   
    uint32_t pixel = LCD_Get_Layer0_FrameBuffer();
    uint16_t width = LCD_Get_Layer0_Width();
    uint16_t height = LCD_Get_Layer0_Height();
   
    Dma2d_Handler.Instance = DMA2D;
    Dma2d_Handler.Init.Mode         = DMA2D_R2M;
    if(USB_PIXEL_FORMAT == LTDC_PIXEL_FORMAT_ARGB8888)
    {
        Dma2d_Handler.Init.ColorMode    = DMA2D_OUTPUT_ARGB8888;
    }
    else if(USB_PIXEL_FORMAT == LTDC_PIXEL_FORMAT_RGB888)
    {
        Dma2d_Handler.Init.ColorMode    = DMA2D_OUTPUT_RGB888;
    }
    else if(USB_PIXEL_FORMAT == LTDC_PIXEL_FORMAT_RGB565)
    {
        Dma2d_Handler.Init.ColorMode    = DMA2D_OUTPUT_RGB565;
    }
    else if(USB_PIXEL_FORMAT == LTDC_PIXEL_FORMAT_ARGB1555)
    {
        Dma2d_Handler.Init.ColorMode    = DMA2D_OUTPUT_ARGB1555;
    }
    else if(USB_PIXEL_FORMAT == LTDC_PIXEL_FORMAT_ARGB4444)
    {
        Dma2d_Handler.Init.ColorMode    = DMA2D_OUTPUT_ARGB4444;
    }
    Dma2d_Handler.Init.OutputOffset = 0;    
    
    HAL_DMA2D_Init(&Dma2d_Handler);
      
    HAL_DMA2D_ConfigLayer(&Dma2d_Handler, 0);
    
    HAL_DMA2D_Start(&Dma2d_Handler, color, pixel, width, height);
 
    HAL_DMA2D_PollForTransfer(&Dma2d_Handler, 1000);
}   
/**
  * @brief  使用 DMA2D 将颜色缓冲区绘制到 LCD 指定矩形区域（寄存器直接操作）
  * @param  x1, y1 : 矩形左上角坐标
  * @param  x2, y2 : 矩形右下角坐标
  * @param  color  : 源颜色缓冲区的首地址（像素数据连续存放）
  * @note   源/目标格式由 USB_PIXEL_FORMAT 决定
  */
void LCD_DrawFilledRect(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint8_t *color)
{
    const uint16_t width  = x2 - x1 + 1;
    const uint16_t height = y2 - y1 + 1;

    /* 计算每像素字节数 及 对应的 DMA2D 格式编码 (CM[2:0]) */
    uint8_t bpp;
    uint32_t cm_code;
    switch (USB_PIXEL_FORMAT) {
        case LTDC_PIXEL_FORMAT_ARGB8888: bpp = 4; cm_code = 0x00; break;
        case LTDC_PIXEL_FORMAT_RGB888:   bpp = 3; cm_code = 0x01; break;
        case LTDC_PIXEL_FORMAT_RGB565:   bpp = 2; cm_code = 0x02; break;
        case LTDC_PIXEL_FORMAT_ARGB1555: bpp = 2; cm_code = 0x03; break;
        case LTDC_PIXEL_FORMAT_ARGB4444: bpp = 2; cm_code = 0x04; break;
        default:                         bpp = 2; cm_code = 0x02; break;
    }

    /* 计算目标显存起始地址 */
    uint32_t dst_addr = LCD_Get_Layer0_FrameBuffer() + ((uint32_t)LCD_Get_Layer0_Width() * y1 + x1) * bpp;

    /* 配置 DMA2D 寄存器 */
    // 地址寄存器
    DMA2D->OMAR  = dst_addr;              // 目标地址
    DMA2D->FGMAR = (uint32_t)color;       // 源地址
    DMA2D->FGOR  = 0;                     // 源行偏移（0 = 紧密排列）
    DMA2D->OOR   = LCD_Get_Layer0_Width() - width;     // 目标行偏移（像素数）

    // 像素格式寄存器
    DMA2D->OPFCCR  = (DMA2D->OPFCCR  & ~0x07) | cm_code;  // 输出格式
    DMA2D->FGPFCCR = (DMA2D->FGPFCCR & ~0x07) | cm_code;  // 前景（源）格式
    // 其他控制位保持默认（RBS=0, ALPHA_MODE=0, SWAP=0），与 HAL 默认一致

    // 传输尺寸
    DMA2D->NLR = (width << 16) | height;

    // 模式：M2M
    DMA2D->CR = (DMA2D->CR & ~DMA2D_CR_MODE) | DMA2D_M2M;  // MODE=0 即 M2M

    // 清除所有中断标志（防止残留干扰）
    DMA2D->IFCR = 0x3F;

    /* 启动传输 */
    DMA2D->CR |= DMA2D_CR_START;

    /* 阻塞等待完成 */
    while (DMA2D->CR & DMA2D_CR_START) { __NOP(); }
}

///**
//  * @brief  使用 DMA2D 将颜色缓冲区绘制到 LCD 指定矩形区域（HAL库实现）
//  * @param  x1, y1 : 矩形左上角坐标
//  * @param  x2, y2 : 矩形右下角坐标
//  * @param  color  : 源颜色缓冲区的首地址（像素数据连续存放，每行宽度即为矩形宽度）
//  * @note   源缓冲区和目标 LCD 使用相同的像素格式（由 USB_PIXEL_FORMAT 决定）
//  * @note   此函数会阻塞等待 DMA2D 传输完成，自带超时保护
//  */
//void LCD_DrawFilledRect(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint8_t *color)
//{
//    uint16_t width = x2 - x1 + 1;
//    uint16_t height = y2 - y1 + 1;
//    uint32_t lcd_width = LCD_Get_Layer0_Width();
//    uint32_t fb_addr = LCD_Get_Layer0_FrameBuffer();

//    /* 计算每像素字节数 */
//    uint8_t bpp = 2; // 默认 RGB565
//    switch (USB_PIXEL_FORMAT) {
//        case LTDC_PIXEL_FORMAT_ARGB8888:
//            bpp = 4;
//            break;
//        case LTDC_PIXEL_FORMAT_RGB888:
//            bpp = 3;
//            break;
//        case LTDC_PIXEL_FORMAT_RGB565:
//        case LTDC_PIXEL_FORMAT_ARGB1555:
//        case LTDC_PIXEL_FORMAT_ARGB4444:
//            bpp = 2;
//            break;
//        default:
//            bpp = 2;
//            break;
//    }

//    /* 计算目标显存起始地址 */
//    uint32_t dst_addr = fb_addr + ((uint32_t)lcd_width * y1 + x1) * bpp;

//    /* 配置 DMA2D 句柄（全局 Dma2d_Handler） */
//    Dma2d_Handler.Instance = DMA2D;
//    Dma2d_Handler.Init.Mode = DMA2D_M2M;  // 存储器到存储器（直接拷贝，无颜色转换）

//    // 设置输出颜色模式（与源格式一致）
//    switch (USB_PIXEL_FORMAT) {
//        case LTDC_PIXEL_FORMAT_ARGB8888: Dma2d_Handler.Init.ColorMode = DMA2D_OUTPUT_ARGB8888; break;
//        case LTDC_PIXEL_FORMAT_RGB888:   Dma2d_Handler.Init.ColorMode = DMA2D_OUTPUT_RGB888;   break;
//        case LTDC_PIXEL_FORMAT_RGB565:   Dma2d_Handler.Init.ColorMode = DMA2D_OUTPUT_RGB565;   break;
//        case LTDC_PIXEL_FORMAT_ARGB1555: Dma2d_Handler.Init.ColorMode = DMA2D_OUTPUT_ARGB1555; break;
//        case LTDC_PIXEL_FORMAT_ARGB4444: Dma2d_Handler.Init.ColorMode = DMA2D_OUTPUT_ARGB4444; break;
//        default:                         Dma2d_Handler.Init.ColorMode = DMA2D_OUTPUT_RGB565;   break;
//    }
//    Dma2d_Handler.Init.OutputOffset = lcd_width - width;   // 目标行偏移（像素数）
////    Dma2d_Handler.Init.AlphaInverted = DMA2D_REGULAR_ALPHA;
////    Dma2d_Handler.Init.RedBlueSwap = DMA2D_RB_REGULAR;
////    Dma2d_Handler.Init.LineOffsetMode = DMA2D_LOM_PIXELS;
////    Dma2d_Handler.Init.BytesSwap = DMA2D_BYTES_REGULAR;

//    HAL_DMA2D_Init(&Dma2d_Handler);  // 将配置写入寄存器

//    /* 配置前景层（源）参数 */
//    DMA2D_LayerCfgTypeDef layerCfg;
//    layerCfg.InputOffset = 0;   // 源缓冲区紧密排列，无行偏移
//    // 输入颜色模式与输出相同
//    switch (USB_PIXEL_FORMAT) {
//        case LTDC_PIXEL_FORMAT_ARGB8888: layerCfg.InputColorMode = DMA2D_INPUT_ARGB8888; break;
//        case LTDC_PIXEL_FORMAT_RGB888:   layerCfg.InputColorMode = DMA2D_INPUT_RGB888;   break;
//        case LTDC_PIXEL_FORMAT_RGB565:   layerCfg.InputColorMode = DMA2D_INPUT_RGB565;   break;
//        case LTDC_PIXEL_FORMAT_ARGB1555: layerCfg.InputColorMode = DMA2D_INPUT_ARGB1555; break;
//        case LTDC_PIXEL_FORMAT_ARGB4444: layerCfg.InputColorMode = DMA2D_INPUT_ARGB4444; break;
//        default:                         layerCfg.InputColorMode = DMA2D_INPUT_RGB565;   break;
//    }
//    layerCfg.AlphaMode = DMA2D_NO_MODIF_ALPHA;
//    layerCfg.InputAlpha = 0xFF;
////    layerCfg.AlphaInverted = DMA2D_REGULAR_ALPHA;
////    layerCfg.RedBlueSwap = DMA2D_RB_REGULAR;
////    layerCfg.ChromaSubSampling = DMA2D_NO_CSS;
//    Dma2d_Handler.LayerCfg[DMA2D_FOREGROUND_LAYER] = layerCfg;
//    HAL_DMA2D_ConfigLayer(&Dma2d_Handler, DMA2D_FOREGROUND_LAYER);

//    /* 启动传输 */
//    HAL_DMA2D_Start(&Dma2d_Handler, (uint32_t)color, dst_addr, width, height);

//    /* 等待传输完成（超时 1000ms） */
//    if (HAL_DMA2D_PollForTransfer(&Dma2d_Handler, 1000) != HAL_OK) {
//        // 超时或错误，可根据需要添加处理
//        // 例如：__HAL_DMA2D_CLEAR_FLAG(&Dma2d_Handler, DMA2D_FLAG_TC);
//        // 或 Error_Handler();
//    }
//}

void LCD_DrawPixel(uint16_t Xpos, uint16_t Ypos, uint32_t RGB_Code)
{

    uint32_t fb_addr = LCD_Get_Layer0_FrameBuffer();
    uint32_t lcd_width = LCD_Get_Layer0_Width();
    
    /* 计算当前像素在帧缓冲区中的偏移量 */
    uint32_t pixel_offset = Ypos * lcd_width + Xpos;

    switch (USB_PIXEL_FORMAT)
    {
        case LTDC_PIXEL_FORMAT_ARGB8888:
        {
            /* ARGB8888: 每个像素4字节 (A:8 R:8 G:8 B:8) */
            *(__IO uint32_t*)(fb_addr + (4 * pixel_offset)) = RGB_Code;
            break;
        }

        case LTDC_PIXEL_FORMAT_RGB888:
        {
            /* RGB888: 每个像素3字节 (R:8 G:8 B:8) */
            uint32_t byte_offset = 3 * pixel_offset;
            *(__IO uint8_t*)(fb_addr + byte_offset)     = (uint8_t)(RGB_Code & 0xFF);             // Blue
            *(__IO uint8_t*)(fb_addr + byte_offset + 1) = (uint8_t)((RGB_Code >> 8) & 0xFF);      // Green
            *(__IO uint8_t*)(fb_addr + byte_offset + 2) = (uint8_t)((RGB_Code >> 16) & 0xFF);     // Red
            break;
        }

        case LTDC_PIXEL_FORMAT_RGB565:
        {
            /* RGB565: 每个像素2字节 (R:5 G:6 B:5) */
            uint16_t color_565 = ((RGB_Code >> 19) & 0x1F) << 11 |  // 取R的高5位
                                 ((RGB_Code >> 10) & 0x3F) << 5  |  // 取G的高6位
                                 ((RGB_Code >> 3)  & 0x1F);         // 取B的高5位
            *(__IO uint16_t*)(fb_addr + (2 * pixel_offset)) = color_565;
            break;
        }

        case LTDC_PIXEL_FORMAT_ARGB1555:
        {
            /* ARGB1555: 每个像素2字节 (A:1 R:5 G:5 B:5) */
            // 提取最高位作为Alpha通道 (0=透明, 1=不透明)，其余取高5位
            uint16_t color_1555 = ((RGB_Code >> 31) & 0x1) << 15 |  // A (取bit 31)
                                  ((RGB_Code >> 19) & 0x1F) << 10 | // R (取高5位)
                                  ((RGB_Code >> 11) & 0x1F) << 5  | // G (取高5位)
                                  ((RGB_Code >> 3)  & 0x1F);        // B (取高5位)
            *(__IO uint16_t*)(fb_addr + (2 * pixel_offset)) = color_1555;
            break;
        }

        case LTDC_PIXEL_FORMAT_ARGB4444:
        {
            /* ARGB4444: 每个像素2字节 (A:4 R:4 G:4 B:4) */
            // 各通道均取32位颜色值的高4位
            uint16_t color_4444 = ((RGB_Code >> 28) & 0xF) << 12 |  // A (取高4位)
                                  ((RGB_Code >> 20) & 0xF) << 8  |  // R (取高4位)
                                  ((RGB_Code >> 12) & 0xF) << 4  |  // G (取高4位)
                                  ((RGB_Code >> 4)  & 0xF);         // B (取高4位)
            *(__IO uint16_t*)(fb_addr + (2 * pixel_offset)) = color_4444;
            break;
        }

        case LTDC_PIXEL_FORMAT_AL88:
        {
            /* AL88: 每个像素2字节 (Alpha:8 Luminance/索引:8) */
            // 高8位为Alpha透明度，低8位为亮度或调色板索引
            uint16_t al88_color = ((RGB_Code >> 24) & 0xFF) << 8 |  // Alpha (取高8位)
                                   (RGB_Code & 0xFF);               // Luminance (取低8位)
            *(__IO uint16_t*)(fb_addr + (2 * pixel_offset)) = al88_color;
            break;
        }

        case LTDC_PIXEL_FORMAT_AL44:
        {
            /* AL44: 每个像素1字节 (Alpha:4 Luminance/索引:4) */
            // 高4位为Alpha，低4位为亮度或索引
            uint8_t al44_color = ((RGB_Code >> 28) & 0xF) << 4 |    // Alpha (取高4位)
                                 ((RGB_Code >> 0) & 0xF);           // Luminance (取低4位)
            *(__IO uint8_t*)(fb_addr + (1 * pixel_offset)) = al44_color;
            break;
        }

        case LTDC_PIXEL_FORMAT_L8:
        {
            /* L8: 每个像素1字节 (Luminance/索引:8) */
            // 直接使用低8位作为亮度值或CLUT调色板索引
            *(__IO uint8_t*)(fb_addr + (1 * pixel_offset)) = (uint8_t)(RGB_Code & 0xFF);
            break;
        }

        default:
            break;
    }
}


/**
 * @brief 在指定位置显示一个字符（不覆盖背景）
 * @param x 起始X坐标（像素）
 * @param y 起始Y坐标（像素）
 * @param character 要显示的ASCII字符
 * @param font_size 字体大小（16, 24, 32）
 * @param text_color 文字颜色（ARGB888 格式的 32 位颜色值）
 * @retval 无
 */
void Lcd_Display_Character(uint16_t x, uint16_t y, char character, uint8_t font_size, uint32_t text_color)
{

    if (character < ' ' || character > '~')   return;
    
    uint16_t screen_width = LCD_Get_Layer0_Width();
    uint16_t screen_height = LCD_Get_Layer0_Height();
    
    if (x >= screen_width || y >= screen_height)  return;
    
    uint16_t font_data_size = (font_size / 8 + ((font_size % 8) ? 1 : 0)) * (font_size / 2);
    
    uint8_t char_index = character - ' ';
    
    const uint8_t *font_bitmap;
    
    if(font_size == 16)
    {
         font_bitmap = (const uint8_t *)font16[char_index];
    }
    else if(font_size == 24)
    {
         font_bitmap = (const uint8_t *)font24[char_index];
    }
    else if(font_size == 32)
    {
         font_bitmap = (const uint8_t *)font32[char_index];
    }    
    
    if (font_bitmap == NULL)  return;  
    
    uint16_t current_y = y;
    uint16_t current_x = x;
    uint8_t bitmap_byte;
    uint8_t bit_position;
    
    for (uint16_t byte_index = 0; byte_index < font_data_size; byte_index++) 
    {
        bitmap_byte = font_bitmap[byte_index];
        
        for (bit_position = 0; bit_position < 8; bit_position++) 
        {
            if (current_y >= screen_height)  return;
            
            if (bitmap_byte & 0x80) 
            {
                LCD_DrawPixel(current_x, current_y, text_color);
            }
            
            bitmap_byte <<= 1;
            current_y++;
            
            if ((current_y - y) >= font_size) 
            {
                current_y = y;   
                current_x++;     
                
                if (current_x >= screen_width)  return;
                
                break; 
            }
        }
    }
}


/**
 * @brief 在指定矩形区域内显示字符串（支持自动换行和换行符检测）
 * @param start_x 起始X坐标
 * @param start_y 起始Y坐标
 * @param area_width 显示区域宽度
 * @param area_height 显示区域高度
 * @param font_size 字体大小（16, 24, 32）
 * @param text 要显示的字符串（必须以NULL结尾）
 * @param text_color 文字颜色
 * @retval 无
 */
void Lcd_Display_String(uint16_t start_x, uint16_t start_y, 
                       uint16_t area_width, uint16_t area_height,
                       uint8_t font_size, const char *text, uint32_t text_color)
{

    if (text == NULL || *text == '\0')  return; 
    
    uint16_t screen_width = LCD_Get_Layer0_Width();
    uint16_t screen_height = LCD_Get_Layer0_Height();
    
    if (start_x >= screen_width || start_y >= screen_height)  return;
    
    uint16_t max_x = (start_x + area_width > screen_width) ? screen_width : (start_x + area_width);
    uint16_t max_y = (start_y + area_height > screen_height) ? screen_height : (start_y + area_height);
    
    uint16_t current_x = start_x;
    uint16_t current_y = start_y;
    uint16_t char_width = font_size / 2;
    uint16_t line_height = font_size;    
    
    while (*text != '\0') 
    {
        if (*text == '\n') 
        {
            current_x = start_x;
            current_y += line_height;
            
            if (*(text + 1) == '\r') 
            {
                text++;
            }
            if (current_y + line_height > max_y)  break;
            
            text++; 
            continue;
        }
        
        if (*text == '\r') 
        {
            if (*(text + 1) != '\n') 
            {
                current_x = start_x; 
            }
            text++;
            continue;
        }
        
        if (*text < ' ' || *text > '~') 
        {
            text++; 
            continue;
        }
        
        if (current_x + char_width > max_x) 
        {
            current_x = start_x;
            current_y += line_height; 
            
            if (current_y + line_height > max_y)  break;
        }
        
        Lcd_Display_Character(current_x, current_y, *text, font_size, text_color);
        
        current_x += char_width;
        text++;
    }
}

/**
 * @brief 在指定位置显示一个 24×24 点阵中文字符（不覆盖背景）
 * @param x 起始 X 坐标（像素）
 * @param y 起始 Y 坐标（像素）
 * @param char_index 汉字在字体数组中的索引
 * @param text_color 文字颜色（ARGB888 格式的 32 位颜色值）
 * @retval 无
 */
void Lcd_Display_Chinese_Character(uint16_t x, uint16_t y, uint8_t char_index, uint32_t text_color)
{
    
    uint16_t screen_width = LCD_Get_Layer0_Width();
    uint16_t screen_height = LCD_Get_Layer0_Height();
    
    if (x >= screen_width || y >= screen_height) return;
    
    /* 获取字体数据指针 */
    const uint8_t *font_bitmap = font24_cn[char_index]; // 每个字符 72 字节
    
    /* 遍历 24 列（横向） */
    for (uint8_t col = 0; col < 24; col++)
    {
        /* 每列 3 字节（因为 24 行 ÷ 8 = 3 字节） */
        uint32_t col_data = ((uint32_t)font_bitmap[col * 3] << 16) |
                            ((uint32_t)font_bitmap[col * 3 + 1] << 8) |
                            (uint32_t)font_bitmap[col * 3 + 2];
        
        /* 遍历该列的 24 行（纵向） */
        for (uint8_t row = 0; row < 24; row++)
        {
            uint16_t pixel_x = x + col;
            uint16_t pixel_y = y + row;
            
            /* 检查是否超出屏幕范围 */
            if (pixel_x >= screen_width || pixel_y >= screen_height) continue;
            
            /* 判断该位是否为 1（即需要绘制） */
            if (col_data & (1 << (23 - row))) // 高位对应上方像素
            {
                LCD_DrawPixel(pixel_x, pixel_y, text_color);
            }
        }
    }
}

/**
 * @brief 在指定区域显示一串中文字符（支持自动换行）
 * @param start_x 起始 X 坐标
 * @param start_y 起始 Y 坐标
 * @param area_width 显示区域宽度（像素）
 * @param area_height 显示区域高度（像素）
 * @param text 要显示的汉字索引数组
 * @param text_len 数组长度（汉字个数）
 * @param text_color 文字颜色
 * @retval 无
 */
void Lcd_Display_Chinese_String(uint16_t start_x, uint16_t start_y,
                                uint16_t area_width, uint16_t area_height,
                                const uint8_t *text, uint16_t text_len,
                                uint32_t text_color)
{
    if (text == NULL || text_len == 0) return;
    
    uint16_t screen_width = LCD_Get_Layer0_Width();
    uint16_t screen_height = LCD_Get_Layer0_Height();
    
    if (start_x >= screen_width || start_y >= screen_height) return;
    
    uint16_t max_x = (start_x + area_width > screen_width) ? screen_width : (start_x + area_width);
    uint16_t max_y = (start_y + area_height > screen_height) ? screen_height : (start_y + area_height);
    
    uint16_t current_x = start_x;
    uint16_t current_y = start_y;
    uint16_t char_width = 24;   // 每个汉字宽度 24 像素
    uint16_t char_height = 24;  // 每个汉字高度 24 像素
    
    for (uint16_t i = 0; i < text_len; i++)
    {
        /* 检查是否需要换行 */
        if (current_x + char_width > max_x)
        {
            current_x = start_x;
            current_y += char_height;
            if (current_y + char_height > max_y) break; // 超出区域高度则停止
        }
        
        /* 显示单个汉字 */
        Lcd_Display_Chinese_Character(current_x, current_y, text[i], text_color);
        
        /* 移动到下一个字符位置 */
        current_x += char_width;
    }
}

/**
 * @brief 在指定位置显示一个字符（支持自定义文字和背景颜色）
 * @param x 起始X坐标（像素）
 * @param y 起始Y坐标（像素）
 * @param character 要显示的ASCII字符
 * @param font_size 字体大小（16, 24, 32）
 * @param text_color 文字颜色（ARGB888 格式的 32 位颜色值）
 * @param bg_color 背景颜色（ARGB888 格式的 32 位颜色值）
 * @retval 无
 */
void Lcd_Display_Character_Bg(uint16_t x, uint16_t y, char character, uint8_t font_size, uint32_t text_color, uint32_t bg_color)
{
    if (character < ' ' || character > '~')   return;
    
    uint16_t screen_width = LCD_Get_Layer0_Width();
    uint16_t screen_height = LCD_Get_Layer0_Height();
    
    if (x >= screen_width || y >= screen_height)  return;
    
    uint16_t font_data_size = (font_size / 8 + ((font_size % 8) ? 1 : 0)) * (font_size / 2);
    
    uint8_t char_index = character - ' ';
    
    const uint8_t *font_bitmap;
    
    if(font_size == 16)
    {
         font_bitmap = (const uint8_t *)font16[char_index];
    }
    else if(font_size == 24)
    {
         font_bitmap = (const uint8_t *)font24[char_index];
    }
    else if(font_size == 32)
    {
         font_bitmap = (const uint8_t *)font32[char_index];
    }
    
    if (font_bitmap == NULL)  return;  
    
    uint16_t current_y = y;
    uint16_t current_x = x;
    uint8_t bitmap_byte;
    uint8_t bit_position;
    
    for (uint16_t byte_index = 0; byte_index < font_data_size; byte_index++) 
    {
        bitmap_byte = font_bitmap[byte_index];
        
        for (bit_position = 0; bit_position < 8; bit_position++) 
        {
            if (current_y >= screen_height)  return;
            
            // 根据当前位的值来决定是画文字颜色还是背景颜色
            if (bitmap_byte & 0x80) 
            {
                LCD_DrawPixel(current_x, current_y, text_color); // 字模为1，绘制文字颜色
            }
            else 
            {
                LCD_DrawPixel(current_x, current_y, bg_color);   // 字模为0，绘制背景颜色
            }
            
            bitmap_byte <<= 1;
            current_y++;
            
            if ((current_y - y) >= font_size) 
            {
                current_y = y;   
                current_x++;     
                
                if (current_x >= screen_width)  return;
                
                break; 
            }
        }
    }
}

/*********************************************END OF FILE**********************/
