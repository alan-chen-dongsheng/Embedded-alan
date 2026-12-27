#ifndef __BSP_TP_I2C_H
#define	__BSP_TP_I2C_H

#include "stm32f4xx.h"

extern I2C_HandleTypeDef hi2c2;

/*I2C时钟引脚*/
#define TP_I2C_SCL_PIN           GPIO_PIN_4                 
#define TP_I2C_SCL_GPIO_PORT     GPIOH   
/*I2C数据引脚*/
#define TP_I2C_SDA_PIN           GPIO_PIN_5                 
#define TP_I2C_SDA_GPIO_PORT     GPIOH 

void TP_I2C_Config(void);
void TP_I2C_Pin_Init(void);




/*触摸芯片复位引脚*/
#define TP_RST_GPIO_PIN          GPIO_PIN_11
#define TP_RST_GPIO_PORT         GPIOD
/*触摸芯片信号引脚*/
#define TP_INT_GPIO_PIN          GPIO_PIN_13
#define TP_INT_GPIO_PORT         GPIOD
#define TP_INT_EXTI_IRQN         EXTI15_10_IRQn
#define TP_INT_EXTI_IRQHANDLER_FUN  EXTI15_10_IRQHandler

void TP_Rest(void);
void TP_INT_ENABLE(uint8_t state);

#endif /* __BSP_TP_I2C_H */
