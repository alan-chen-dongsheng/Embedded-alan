/**
  ******************************************************************************
  * @file    bsp_.c
  * @author  embedfire
  * @brief   
  ******************************************************************************
  * @attention
  *
  ******************************************************************************
  */
  
#include <stdio.h>
#include "bsp_tp_i2c.h"
#include "gtxxx.h"
#include "bsp_lcd_touch.h"

enum TouchIC   touch_ic;
uint8_t        touch_max_ponts;
uint8_t        touch_id_temp[5]; 
int8_t         touch_points_num;
Touch_Point_t  touch_points[10];

GT_Reg_Point_t gt_reg_points[GT_PRODUCT_MAX_POINTS];


uint8_t LCD_Touch_Config(void)
{        
    uint8_t ret = 0;
   
    ret = Gt_Init();
      
    if(ret == 0)
    {      
        touch_ic = GTXXX;       
        touch_max_ponts = Gt_Get_Max_Points();
        Gt_Get_ID_Temp(touch_id_temp);
 
        printf("GT ID : %s \r\n",touch_id_temp);
        printf("Max ponts num : %d\r\n",touch_max_ponts);     
    }
    else
    {  
       printf("LCD_Touch_Init Error ret %d \r\n",ret);        
    }  

    return ret;
}



void LCD_Touch_Point_Debug(Touch_Point_t* p_data,int8_t points_num)
{
    #if EANBLE_LCD_TOUCH_DEBUG
    
    if(points_num > 0)
    {
        printf("Points : %d \r\n",points_num);  
        
        for(int i = 0; i < points_num; i++)
        {                  
                printf("P %d: ",i+1);
                printf("X %d  ",p_data[i].x);
                printf("Y %d  ",p_data[i].y); 
                printf("\r\n");               
        } 
        printf("\r\n\r\n"); 
    }
    
    #endif    
}



uint8_t LCD_Touch_Get_Points_Data(Touch_Point_t* p_data,int8_t* p_num)
{
   uint8_t ret = 0; 
       
   switch(touch_ic)
   {     
       case  GTXXX:
       {       
           ret = Gt_Get_Points_Data(gt_reg_points,p_num);
           
           if(ret != 0)
           {
               return ret;
           }          
            
           if(*p_num > 0)
           {
                for(int i = 0; i < *p_num; i++)
                {                  
                        p_data[i].x = (gt_reg_points[i].x_h & 0xF) << 8 | gt_reg_points[i].x_l;
                        p_data[i].y = (gt_reg_points[i].y_h & 0xF) << 8 | gt_reg_points[i].y_l;                 
                }                         
           }           
                  
           break;               
       }
           
       default:
           break;      
   }   
 
   LCD_Touch_Point_Debug(p_data,*p_num);
  
   return ret;
}


void TP_INT_EXTI_IRQHANDLER_FUN(void)
{   
    if(__HAL_GPIO_EXTI_GET_IT(TP_INT_GPIO_PIN) != RESET) //确保是否产生了EXTI Line中断
    {	
        LCD_Touch_Get_Points_Data(touch_points,&touch_points_num);
           
        __HAL_GPIO_EXTI_CLEAR_IT(TP_INT_GPIO_PIN);   //清除中断标志位  
    }             
}

/**
 * @brief 获取第一个触摸点的坐标，供 LVGL 调用
 * @param x 输出参数：触摸点 X 坐标
 * @param y 输出参数：触摸点 Y 坐标
 * @return 1: 有触摸按下; 0: 无触摸或读取失败
 */
int GTP_Execu(int *x, int *y)
{
    // 定义一个足够大的静态数组来接收所有触摸点数据
    // 这里直接按最大支持点数(如GT1151的10点)来定义，防止底层驱动写入时越界
    static GT_Reg_Point_t touch_points[10]; 
    int8_t point_num = 0;

    // 调用你原本不变的底层驱动函数
    uint8_t ret = Gt_Get_Points_Data(touch_points, &point_num);

    // 如果I2C通信成功，且当前屏幕上有至少1个触摸点
    if (ret == 0 && point_num > 0) {
        // 取出第一个触摸点（数组下标为0）的高低八位并合并
        *x = (touch_points[0].x_h << 8) | touch_points[0].x_l;
        *y = (touch_points[0].y_h << 8) | touch_points[0].y_l;
        
        return 1; // 返回 1 代表按下 (LV_INDEV_STATE_PR)
    }
    
    return 0; // 返回 0 代表释放或无数据 (LV_INDEV_STATE_REL)
}

/*********************************************END OF FILE**********************/
