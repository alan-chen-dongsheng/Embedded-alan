/**
  ******************************************************************************
  * @file    gtxxx.c
  * @author  embedfire
  * @brief   
  ******************************************************************************
  * @attention
  *
  ******************************************************************************
  */

#include <string.h>
#include <stdio.h>
#include "bsp_tp_i2c.h"
#include "gtxxx.h"

uint8_t gt_addr_try[2] = {0x28,0xBA};
uint8_t gt_addr_use;
uint8_t gt_max_points;
uint8_t gt_id[5];


uint8_t Gt_Reg_Write(uint8_t addr,uint16_t reg,uint8_t *buffer,uint8_t size)
{    
    uint8_t ret = 0;
    
    if(HAL_I2C_Mem_Write(&hi2c2,GT_ADDR_WRITE(addr),reg,I2C_MEMADD_SIZE_16BIT,buffer,size,1000) != HAL_OK)
    {        
        ret = 1;       
    }
   
    return ret;
}

uint8_t Gt_Reg_Read(uint8_t addr,uint16_t reg,uint8_t *buffer,uint8_t size)
{   
    uint8_t ret = 0;
    
     /* Other Solutions */     
    if(HAL_I2C_Mem_Read(&hi2c2,GT_ADDR_READ(addr),reg,I2C_MEMADD_SIZE_16BIT,buffer,size,1000) != HAL_OK)
    {        
        ret = 1;       
    }  
    
    return ret;       
}


uint8_t Gt_Init(void)
{         
    uint8_t ret = 0;
    TP_I2C_Config();    
    Gt_Rest();         /* 硬件复位 */
    Gt_INT_ENABLE(0);  /* 默认不启用触摸中断 */
    
    for(int i = 0; i < 2; i++)
    {             
        if(Gt_Reg_Read(gt_addr_try[i],GT_REG_PRODUCT_ID,gt_id,GT_PRODUCT_ID_SIZE) == 0)             
        {                       
            gt_addr_use = gt_addr_try[i];  
            break;     
        }      
    }
    
      /* Test scan */
//    for(int i = 0; i < 255; i++)
//    {             
//        if(Gt_Reg_Read(i,GT_REG_PRODUCT_ID,gt_id,GT_PRODUCT_ID_SIZE) == 0)             
//        {                       
//            gt_addr_use = i;  
//            break;     
//        }      
//    }    
//         
    if(gt_addr_use == 0)
    {
       ret = 1; /* Fail */
    }         
    
    if(strstr((char*)gt_id,"911"))
    {
        gt_max_points = 5;
    }
    else if(strstr((char*)gt_id,"115"))
    {
        gt_max_points = 10;      
    }
    else if(strstr((char*)gt_id,"917"))
    {
        gt_max_points = 5;      
    }
    else if(strstr((char*)gt_id,"615"))
    {
        gt_max_points = 5;      
    }
    else if(strstr((char*)gt_id,"5688"))
    {
        gt_max_points = 5;
    }
    else if(strstr((char*)gt_id,"9157"))
    {
        gt_max_points = 5;
    }
    else
    {
       printf("Unrecorded ID ? %s \r\n ",gt_id);
       ret = 2; /* Fail */
    } 
    
    return ret;
}

void Gt_Rest(void)
{
    TP_Rest();     
}

void Gt_INT_ENABLE(uint8_t state)
{   
    TP_INT_ENABLE(state);     
}

uint8_t Gt_Get_Max_Points(void)
{
    return gt_max_points; 
}


void Gt_Get_ID_Temp(uint8_t* buffer)
{      
    memcpy(buffer,gt_id,GT_PRODUCT_ID_SIZE);
}


uint8_t Gt_Get_Points_Data(GT_Reg_Point_t* gt_reg_points,int8_t* p_num)
{
    uint8_t ret = 0;    
     
    uint8_t gt_status = 0;
  
    ret = Gt_Reg_Read(gt_addr_use,GT_REG_STATUS,&gt_status,sizeof(gt_status));
       
    if(ret != 0)
    {
       return ret;
    }  
      
    if(GT_REG_STATUS_BUFFER(gt_status))
    {
        *p_num = GT_REG_STATUS_POINTS_NUM(gt_status);
        
        ret = Gt_Reg_Read(gt_addr_use,GT_REG_PONINTS,(uint8_t*)gt_reg_points,sizeof(GT_Reg_Point_t) * gt_max_points);
    
        if(ret != 0)
        {
            return ret;
        }
    
        uint8_t reg_write[1] = {0x00};      
        ret = Gt_Reg_Write(gt_addr_use,GT_REG_STATUS,reg_write,sizeof(reg_write));    
    }
    
    return ret;  
}

/*********************************************END OF FILE**********************/
