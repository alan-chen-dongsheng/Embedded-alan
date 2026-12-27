/**
  ******************************************************************************
  * @file    screen
  * @author  embedfire
  * @brief   
  ******************************************************************************
  * @attention
  *
  ******************************************************************************
  */

#include "screen.h"

screen_item_t      screen_select;

screen_parameter_t screen_device[SCREEN_ITEM_NUM] =
{ 
    /* 5寸屏800x480参数 */
   {  
     .hbp = 46,
     .hfp = 40,
       
     .hsw = 1,       
     .vsw = 3,
       
     .vbp = 23,
     .vfp = 13, 

     .pixel_width = 800,
     .pixel_height = 480,
       
     .comment_clock_2byte = 33, 
     .comment_clock_4byte = 21,      
   },
      
   
    /* 7寸屏800x480参数 */
   {  
     .hbp = 46,
     .hfp = 22,
       
     .hsw = 1,       
     .vsw = 1,
       
     .vbp = 23,
     .vfp = 22, 

     .pixel_width = 800,
     .pixel_height = 480,
       
     .comment_clock_2byte = 33, 
     .comment_clock_4byte = 21,      
   },

   
    /* 4.3寸屏480x272参数 */    
   {
     .hbp = 8,
     .hfp = 4,
       
     .hsw = 41,       
     .vsw = 10,
       
     .vbp = 2,
     .vfp = 4, 

     .pixel_width = 480,
     .pixel_height = 272,
       
     .comment_clock_2byte = 15, 
     .comment_clock_4byte = 15,        
   },

};


void Screen_Set_Item(screen_item_t screen)
{
   screen_select = screen;   
}


screen_item_t Screen_Get_Item(void)
{
   return  screen_select;   
}


screen_parameter_t* Screen_Get_Param(screen_item_t screen)
{
    return &screen_device[screen];
}


/*********************************************END OF FILE**********************/
