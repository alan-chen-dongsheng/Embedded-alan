/**
  ******************************************************************************
  * @file    bsp_lcd_display.c
  * @author  embedfire
  * @brief   
  ******************************************************************************
  * @attention
  *
  ******************************************************************************
  */

#include "bsp_lcd_display.h"
#include "screen.h"

LTDC_HandleTypeDef   hltdc;
LTDC_LayerCfgTypeDef pLayerCfg_0;   
RCC_PeriphCLKInitTypeDef  periph_clk_init_struct; 

void LCD_Display_Init(void)
{     
    screen_parameter_t* param =  Screen_Get_Param(Screen_Get_Item());               
      
    /* 使能LTDC时钟 */
    __HAL_RCC_LTDC_CLK_ENABLE();
    /* 使能DMA2D时钟 */
    __HAL_RCC_DMA2D_CLK_ENABLE(); 
          
    hltdc.Instance = LTDC;
    hltdc.Init.HSPolarity = LTDC_HSPOLARITY_AL;
    hltdc.Init.VSPolarity = LTDC_VSPOLARITY_AL;
    hltdc.Init.DEPolarity = LTDC_DEPOLARITY_AL;
    hltdc.Init.PCPolarity = LTDC_PCPOLARITY_IPC;   
    hltdc.Init.HorizontalSync = param->hsw - 1;
    hltdc.Init.VerticalSync = param->vsw - 1;
    hltdc.Init.AccumulatedHBP = param->hsw + param->hbp - 1;
    hltdc.Init.AccumulatedVBP = param->vsw + param->vbp - 1;
    hltdc.Init.AccumulatedActiveW = param->hsw + param->hbp + param->pixel_width - 1;
    hltdc.Init.AccumulatedActiveH = param->vsw + param->vbp + param->pixel_height - 1;
    hltdc.Init.TotalWidth = param->hsw + param->hbp + param->pixel_width + param->hfp- 1;
    hltdc.Init.TotalHeigh = param->vsw + param->vbp + param->pixel_height + param->vfp- 1;
    /* 液晶屏时钟配置 */
    /* PLLSAI_VCO Input = HSE_VALUE/PLL_M = 1 Mhz */
    /* PLLSAI_VCO Output = PLLSAI_VCO Input * PLLSAIN = 192 Mhz */
    /* PLLLCDCLK = PLLSAI_VCO Output/PLLSAIR = 192/2 = 96 Mhz */
    /* LTDC clock frequency = PLLLCDCLK / LTDC_PLLSAI_DIVR_4 = 96/4 = 24Mhz */
    periph_clk_init_struct.PeriphClockSelection = RCC_PERIPHCLK_LTDC;
    periph_clk_init_struct.PLLSAI.PLLSAIN = 180;
    periph_clk_init_struct.PLLSAI.PLLSAIR = 2;
    periph_clk_init_struct.PLLSAIDivR = RCC_PLLSAIDIVR_4;
    HAL_RCCEx_PeriphCLKConfig(&periph_clk_init_struct);
    
    hltdc.Init.Backcolor.Blue = 0;
    hltdc.Init.Backcolor.Green = 0;
    hltdc.Init.Backcolor.Red = 0;      
    if (HAL_LTDC_Init(&hltdc) != HAL_OK)
    {
        while(1);
    }      
         
    pLayerCfg_0.WindowX0 = 0;
    pLayerCfg_0.WindowX1 = param->pixel_width;
    pLayerCfg_0.WindowY0 = 0;
    pLayerCfg_0.WindowY1 = param->pixel_height;
    pLayerCfg_0.PixelFormat = USB_PIXEL_FORMAT;   
    pLayerCfg_0.Alpha = 255;
    pLayerCfg_0.Alpha0 = 0;
    pLayerCfg_0.Backcolor.Blue = 0;
    pLayerCfg_0.Backcolor.Green = 0;
    pLayerCfg_0.Backcolor.Red = 0;    
    pLayerCfg_0.BlendingFactor1 = LTDC_BLENDING_FACTOR1_PAxCA;
    pLayerCfg_0.BlendingFactor2 = LTDC_BLENDING_FACTOR2_PAxCA;
    pLayerCfg_0.FBStartAdress = LTDC_LAYER0_FRAMEBUFFER;
    pLayerCfg_0.ImageWidth = param->pixel_width;
    pLayerCfg_0.ImageHeight = param->pixel_height;
    if (HAL_LTDC_ConfigLayer(&hltdc, &pLayerCfg_0, 0) != HAL_OK)
    {
        while(1);
    }
}

void LCD_Display_SwapFrameBuffer(uint32_t address)
{
    uint32_t start = HAL_GetTick();

    HAL_LTDC_SetAddress_NoReload(&hltdc, address, 0);
    __HAL_LTDC_CLEAR_FLAG(&hltdc, LTDC_FLAG_RR);
    HAL_LTDC_Reload(&hltdc, LTDC_RELOAD_VERTICAL_BLANKING);

    while ((__HAL_LTDC_GET_FLAG(&hltdc, LTDC_FLAG_RR) == RESET) &&
           ((HAL_GetTick() - start) < 50U))
    {
    }
    __HAL_LTDC_CLEAR_FLAG(&hltdc, LTDC_FLAG_RR);
}


void LCD_Display_Pin_Init(void)
{   
    GPIO_InitTypeDef GPIO_InitStruct;

    /* 使能LCD使用到的引脚时钟 */
    __GPIOA_CLK_ENABLE();       
    __GPIOB_CLK_ENABLE(); 
    __GPIOC_CLK_ENABLE(); 
    __GPIOD_CLK_ENABLE();  
    __GPIOE_CLK_ENABLE(); 
    __GPIOF_CLK_ENABLE();    
    __GPIOG_CLK_ENABLE(); 
    __GPIOH_CLK_ENABLE();    
    __GPIOI_CLK_ENABLE(); 

    /* 红色数据线 */  
    GPIO_InitStruct.Pin =   LTDC_R0_GPIO_PIN;    
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Mode  = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull  = GPIO_PULLUP;
    GPIO_InitStruct.Alternate = LTDC_R0_AF;
    HAL_GPIO_Init(LTDC_R0_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin =   LTDC_R1_GPIO_PIN; 
    GPIO_InitStruct.Alternate = LTDC_R1_AF;
    HAL_GPIO_Init(LTDC_R1_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin =   LTDC_R2_GPIO_PIN; 
    GPIO_InitStruct.Alternate = LTDC_R2_AF;
    HAL_GPIO_Init(LTDC_R2_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin =   LTDC_R3_GPIO_PIN; 
    GPIO_InitStruct.Alternate = LTDC_R3_AF;
    HAL_GPIO_Init(LTDC_R3_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin =   LTDC_R4_GPIO_PIN; 
    GPIO_InitStruct.Alternate = LTDC_R4_AF;
    HAL_GPIO_Init(LTDC_R4_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin =   LTDC_R5_GPIO_PIN; 
    GPIO_InitStruct.Alternate = LTDC_R5_AF;
    HAL_GPIO_Init(LTDC_R5_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin =   LTDC_R6_GPIO_PIN; 
    GPIO_InitStruct.Alternate = LTDC_R6_AF;
    HAL_GPIO_Init(LTDC_R6_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin =   LTDC_R7_GPIO_PIN; 
    GPIO_InitStruct.Alternate = LTDC_R7_AF;
    HAL_GPIO_Init(LTDC_R7_GPIO_PORT, &GPIO_InitStruct);

    /* 绿色数据线 */
    GPIO_InitStruct.Pin =   LTDC_G0_GPIO_PIN; 
    GPIO_InitStruct.Alternate = LTDC_G0_AF;
    HAL_GPIO_Init(LTDC_G0_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin =   LTDC_G1_GPIO_PIN; 
    GPIO_InitStruct.Alternate = LTDC_G1_AF;
    HAL_GPIO_Init(LTDC_G1_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin =   LTDC_G2_GPIO_PIN;
    GPIO_InitStruct.Alternate = LTDC_G2_AF;
    HAL_GPIO_Init(LTDC_G2_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin =   LTDC_G3_GPIO_PIN;
    GPIO_InitStruct.Alternate = LTDC_G3_AF;
    HAL_GPIO_Init(LTDC_G3_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin =   LTDC_G4_GPIO_PIN;
    GPIO_InitStruct.Alternate = LTDC_G4_AF;
    HAL_GPIO_Init(LTDC_G4_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin =   LTDC_G5_GPIO_PIN;
    GPIO_InitStruct.Alternate = LTDC_G5_AF;
    HAL_GPIO_Init(LTDC_G5_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin =   LTDC_G6_GPIO_PIN;
    GPIO_InitStruct.Alternate = LTDC_G6_AF;
    HAL_GPIO_Init(LTDC_G6_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin =   LTDC_G7_GPIO_PIN;
    GPIO_InitStruct.Alternate = LTDC_G7_AF;
    HAL_GPIO_Init(LTDC_G7_GPIO_PORT, &GPIO_InitStruct);

    /* 蓝色数据线 */
    GPIO_InitStruct.Pin =   LTDC_B0_GPIO_PIN;
    GPIO_InitStruct.Alternate = LTDC_B0_AF;
    HAL_GPIO_Init(LTDC_B0_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin =   LTDC_B1_GPIO_PIN;
    GPIO_InitStruct.Alternate = LTDC_B1_AF;
    HAL_GPIO_Init(LTDC_B1_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin =   LTDC_B2_GPIO_PIN;
    GPIO_InitStruct.Alternate = LTDC_B2_AF;
    HAL_GPIO_Init(LTDC_B2_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin =   LTDC_B3_GPIO_PIN;
    GPIO_InitStruct.Alternate = LTDC_B3_AF;
    HAL_GPIO_Init(LTDC_B3_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin =   LTDC_B4_GPIO_PIN;
    GPIO_InitStruct.Alternate = LTDC_B4_AF;
    HAL_GPIO_Init(LTDC_B4_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin =   LTDC_B5_GPIO_PIN;
    GPIO_InitStruct.Alternate = LTDC_B5_AF;
    HAL_GPIO_Init(LTDC_B5_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin =   LTDC_B6_GPIO_PIN;
    GPIO_InitStruct.Alternate = LTDC_B6_AF;
    HAL_GPIO_Init(LTDC_B6_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin =   LTDC_B7_GPIO_PIN;
    GPIO_InitStruct.Alternate = LTDC_B7_AF;
    HAL_GPIO_Init(LTDC_B7_GPIO_PORT, &GPIO_InitStruct);

    /* 控制信号线 */
    GPIO_InitStruct.Pin = LTDC_CLK_GPIO_PIN;
    GPIO_InitStruct.Alternate = LTDC_CLK_AF;
    HAL_GPIO_Init(LTDC_CLK_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = LTDC_HSYNC_GPIO_PIN;
    GPIO_InitStruct.Alternate = LTDC_HSYNC_AF;
    HAL_GPIO_Init(LTDC_HSYNC_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = LTDC_VSYNC_GPIO_PIN;
    GPIO_InitStruct.Alternate = LTDC_VSYNC_AF;
    HAL_GPIO_Init(LTDC_VSYNC_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = LTDC_DE_GPIO_PIN;
    GPIO_InitStruct.Alternate = LTDC_DE_AF;
    HAL_GPIO_Init(LTDC_DE_GPIO_PORT, &GPIO_InitStruct);

    /* 背光BL 及液晶使能信号DISP */
    GPIO_InitStruct.Pin = LTDC_DISP_GPIO_PIN;                             
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;

    HAL_GPIO_Init(LTDC_DISP_GPIO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = LTDC_BL_GPIO_PIN; 
    HAL_GPIO_Init(LTDC_BL_GPIO_PORT, &GPIO_InitStruct);  
}


void LCD_Display_BL_ENABLE(uint8_t state)
{
	if ( state == 1 )
    {
		 HAL_GPIO_WritePin(LTDC_BL_GPIO_PORT, LTDC_BL_GPIO_PIN ,GPIO_PIN_SET);
         HAL_GPIO_WritePin(LTDC_DISP_GPIO_PORT,LTDC_DISP_GPIO_PIN,GPIO_PIN_SET);//F429V1，7寸RGB能自动拉起，但是5寸还是得手动高电平
    }        
	else if ( state == 0 )
    {
        HAL_GPIO_WritePin(LTDC_BL_GPIO_PORT, LTDC_BL_GPIO_PIN ,GPIO_PIN_RESET);
        HAL_GPIO_WritePin(LTDC_DISP_GPIO_PORT,LTDC_DISP_GPIO_PIN,GPIO_PIN_RESET);
    } 
}


uint16_t LCD_Get_Layer0_Width(void)
{
    return pLayerCfg_0.ImageWidth;  
}

uint16_t LCD_Get_Layer0_Height(void)
{
    return pLayerCfg_0.ImageHeight;   
}

uint32_t LCD_Get_Layer0_FrameBuffer(void)
{
    return pLayerCfg_0.FBStartAdress;   
}

/*********************************************END OF FILE**********************/
