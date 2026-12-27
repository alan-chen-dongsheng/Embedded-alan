/**
  ******************************************************************************
  * @file    bsp_lcd_tp.c
  * @author  embedfire
  * @brief   
  ******************************************************************************
  * @attention
  *
  ******************************************************************************
  */

#include "bsp_tp_i2c.h"

I2C_HandleTypeDef hi2c2;

void TP_I2C_Config(void)
{     
    __HAL_RCC_I2C2_CLK_ENABLE();
    
    hi2c2.Instance = I2C2;
    hi2c2.Init.ClockSpeed = 300000;  
    hi2c2.Init.OwnAddress1 = 01;
    hi2c2.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c2.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c2.Init.OwnAddress2 = 0;
    hi2c2.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c2.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
    if (HAL_I2C_Init(&hi2c2) != HAL_OK)
    {
        while(1);
    }

    /** Configure Analogue filter
    */
    if (HAL_I2CEx_ConfigAnalogFilter(&hi2c2, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
    {
        while(1);
    }

    /** Configure Digital filter
    */
    if (HAL_I2CEx_ConfigDigitalFilter(&hi2c2, 0) != HAL_OK)
    {
        while(1);
    } 
 
    TP_I2C_Pin_Init();   
}


void TP_I2C_Pin_Init(void)
{
    /*           
        PH4   ------>   I2C_SCL        
        PH5   ------>   I2C_SDA         
    */      

    GPIO_InitTypeDef GPIO_InitStruct ={0};    
    
    __HAL_RCC_GPIOH_CLK_ENABLE();
               
    /* I2C */
    GPIO_InitStruct.Pin = TP_I2C_SCL_PIN|TP_I2C_SDA_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF4_I2C2;
    HAL_GPIO_Init(TP_I2C_SCL_GPIO_PORT, &GPIO_InitStruct);      
}






void TP_Rest(void)
{
/*             
    PD11  ------>    TP_RST 
*/          
    GPIO_InitTypeDef GPIO_InitStruct ={0};
       
    __HAL_RCC_GPIOD_CLK_ENABLE();
   
    /* 触摸芯片复位低电平有效，可将其上拉 */
    GPIO_InitStruct.Pin = TP_RST_GPIO_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(TP_RST_GPIO_PORT, &GPIO_InitStruct);
 
	HAL_GPIO_WritePin(TP_RST_GPIO_PORT, TP_RST_GPIO_PIN ,GPIO_PIN_RESET);
	HAL_Delay ( 50 ); 					   

	HAL_GPIO_WritePin(TP_RST_GPIO_PORT, TP_RST_GPIO_PIN ,GPIO_PIN_SET);		 
	HAL_Delay ( 50 ); 	 
}


void TP_INT_ENABLE(uint8_t state)
{ 
    /* 
        PD13 ------>   TP_INT 
    
        当使用触摸信号中断，会尝试高/低电平，电平由芯片具体当前配置而定
        例程与触摸芯片默认配置中，低电平有效，可将其上拉，
     
        该函数可以表示为启用或者屏蔽触摸中断响应
    */    
    if(state == 1)
    {     
        GPIO_InitTypeDef GPIO_InitStruct ={0};        

        __HAL_RCC_GPIOD_CLK_ENABLE();
                                    
        GPIO_InitStruct.Pin = TP_INT_GPIO_PIN;     
        GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING; 
        GPIO_InitStruct.Pull = GPIO_PULLUP;
        HAL_GPIO_Init(TP_INT_GPIO_PORT, &GPIO_InitStruct);
                   
        HAL_NVIC_SetPriority(TP_INT_EXTI_IRQN, 0, 0);
        HAL_NVIC_EnableIRQ(TP_INT_EXTI_IRQN);   
                  
    }
    else
    {       
        HAL_GPIO_DeInit(TP_INT_GPIO_PORT,TP_INT_GPIO_PIN);         
    }   
}

/*********************************************END OF FILE**********************/
