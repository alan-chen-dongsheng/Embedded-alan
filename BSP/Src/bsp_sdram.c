/**
  ******************************************************************************
  * @file    bsp_sdram.c
  * @author  embedfire
  * @brief   
  ******************************************************************************
  * @attention
  *
  ******************************************************************************
  */
  
#include "bsp_sdram.h"  


SDRAM_HandleTypeDef      hsdram1;
FMC_SDRAM_CommandTypeDef command;


static void SDRAM_Initialization_Sequence(SDRAM_HandleTypeDef *hsdram, FMC_SDRAM_CommandTypeDef *Command);


static void SDRAM_delay(__IO uint32_t nCount)
{
  __IO uint32_t index = 0; 
  for(index = (100000 * nCount); index != 0; index--)
  {
  }
}


/**
  * @brief  初始化配置使用SDRAM的FMC及GPIO接口，
  *         本函数在SDRAM读写操作前需要被调用
  * @param  None
  * @retval None
  */
void SDRAM_Config(void)
{ 
    /* 配置FMC接口相关的 GPIO*/
    SDRAM_Pin_Init();

    /* 使能 FMC 时钟 */
    __HAL_RCC_FMC_CLK_ENABLE();

    FMC_SDRAM_TimingTypeDef SdramTiming;

    /** Perform the SDRAM1 memory initialization sequence
    */
    hsdram1.Instance = FMC_SDRAM_DEVICE;
    /* hsdram1.Init */
    hsdram1.Init.SDBank = FMC_SDRAM_BANK2;
    hsdram1.Init.ColumnBitsNumber = FMC_SDRAM_COLUMN_BITS_NUM_8;
    hsdram1.Init.RowBitsNumber = FMC_SDRAM_ROW_BITS_NUM_12;
    hsdram1.Init.MemoryDataWidth = FMC_SDRAM_MEM_BUS_WIDTH_16;
    hsdram1.Init.InternalBankNumber = FMC_SDRAM_INTERN_BANKS_NUM_4;
    hsdram1.Init.CASLatency = FMC_SDRAM_CAS_LATENCY_3;
    hsdram1.Init.WriteProtection = FMC_SDRAM_WRITE_PROTECTION_DISABLE;
    hsdram1.Init.SDClockPeriod = FMC_SDRAM_CLOCK_PERIOD_2;
    hsdram1.Init.ReadBurst = FMC_SDRAM_RBURST_ENABLE;
    hsdram1.Init.ReadPipeDelay = FMC_SDRAM_RPIPE_DELAY_1;
    /* SdramTiming */
    SdramTiming.LoadToActiveDelay = 2;
    SdramTiming.ExitSelfRefreshDelay = 7;
    SdramTiming.SelfRefreshTime = 4;
    SdramTiming.RowCycleDelay = 7;
    SdramTiming.WriteRecoveryTime = 2;
    SdramTiming.RPDelay = 2;
    SdramTiming.RCDDelay = 2;

    if (HAL_SDRAM_Init(&hsdram1, &SdramTiming) != HAL_OK)
    {

    } 
    /* FMC SDRAM device initialization sequence */
    SDRAM_Initialization_Sequence(&hsdram1, &command);     
  
}


/**
  * @brief  初始化控制SDRAM的IO
  * @param  无
  * @retval 无
  */
void SDRAM_Pin_Init(void)
{		
  /* FMC SDRAM GPIO
    
    PF0   ------> FMC_A0
    PF1   ------> FMC_A1
    PF2   ------> FMC_A2
    PF3   ------> FMC_A3
    PF4   ------> FMC_A4
    PF5   ------> FMC_A5
    PF12   ------> FMC_A6
    PF13   ------> FMC_A7
    PF14   ------> FMC_A8
    PF15   ------> FMC_A9
    PG0   ------> FMC_A10
    PG1   ------> FMC_A11
//    PG2   ------> FMC_A12
    PD14   ------> FMC_D0
    PD15   ------> FMC_D1
    PD0   ------> FMC_D2
    PD1   ------> FMC_D3
    PE7   ------> FMC_D4
    PE8   ------> FMC_D5
    PE9   ------> FMC_D6
    PE10   ------> FMC_D7
    PE11   ------> FMC_D8
    PE12   ------> FMC_D9
    PE13   ------> FMC_D10
    PE14   ------> FMC_D11
    PE15   ------> FMC_D12
    PD8   ------> FMC_D13
    PD9   ------> FMC_D14
    PD10   ------> FMC_D15
    PH6   ------> FMC_CS
    PG4   ------> FMC_BA0
    PG5   ------> FMC_BA1
    PC0   ------> FMC_WE
    PF11   ------> FMC_RAS
    PG15   ------> FMC_CAS
    PG8   ------> FMC_CLK
    PH7   ------> FMC_CKE
    PE1   ------> FMC_UDQM
    PE0   ------> FMC_LDQM

  */	
	
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 使能SDRAM相关的GPIO时钟 */
    __HAL_RCC_GPIOD_CLK_ENABLE();    
    __HAL_RCC_GPIOE_CLK_ENABLE();    
    __HAL_RCC_GPIOF_CLK_ENABLE();
    __HAL_RCC_GPIOG_CLK_ENABLE();
    __HAL_RCC_GPIOH_CLK_ENABLE();

    /* 通用 GPIO 配置 */       
    GPIO_InitStructure.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStructure.Pull      = GPIO_PULLUP;
    GPIO_InitStructure.Speed     = GPIO_SPEED_FAST;
    GPIO_InitStructure.Alternate = GPIO_AF12_FMC;
        
    GPIO_InitStructure.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5
                                | GPIO_PIN_11| GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15; 
    HAL_GPIO_Init(GPIOF, &GPIO_InitStructure);

    GPIO_InitStructure.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_8 | GPIO_PIN_15; 
    HAL_GPIO_Init(GPIOG, &GPIO_InitStructure);	

    GPIO_InitStructure.Pin = GPIO_PIN_14 | GPIO_PIN_15 | GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10; 
    HAL_GPIO_Init(GPIOD, &GPIO_InitStructure);	

    GPIO_InitStructure.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11
                                | GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15; 
    HAL_GPIO_Init(GPIOE, &GPIO_InitStructure);	

    GPIO_InitStructure.Pin = GPIO_PIN_6 | GPIO_PIN_7; 
    HAL_GPIO_Init(GPIOH, &GPIO_InitStructure);	

    GPIO_InitStructure.Pin = GPIO_PIN_0; 
    HAL_GPIO_Init(GPIOC, &GPIO_InitStructure);	
			
}


/**
  * @brief  Perform the SDRAM exernal memory inialization sequence
  * @param  hsdram: SDRAM handle
  * @param  Command: Pointer to SDRAM command structure
  * @retval None
  */
static void SDRAM_Initialization_Sequence(SDRAM_HandleTypeDef *hsdram, FMC_SDRAM_CommandTypeDef *Command)
{
    uint32_t tmpr = 0;

    /* 配置命令：开启提供给SDRAM的时钟 */
    Command->CommandMode = FMC_SDRAM_CMD_CLK_ENABLE;
    Command->CommandTarget = FMC_SDRAM_CMD_TARGET_BANK2;
    Command->AutoRefreshNumber = 1;
    Command->ModeRegisterDefinition = 0;
    /* Send the command */
    HAL_SDRAM_SendCommand(hsdram, Command, SDRAM_TIMEOUT);

    /* Inserted delay is equal to 1 ms due to systick time base unit (ms) */
    SDRAM_delay(1);

    /* 配置命令：对所有的bank预充电 */ 
    Command->CommandMode = FMC_SDRAM_CMD_PALL;
    Command->CommandTarget = FMC_SDRAM_CMD_TARGET_BANK2;
    Command->AutoRefreshNumber = 1;
    Command->ModeRegisterDefinition = 0;
    /* Send the command */
    HAL_SDRAM_SendCommand(hsdram, Command, SDRAM_TIMEOUT);   

    /* 配置命令：自动刷新 */   
    Command->CommandMode = FMC_SDRAM_CMD_AUTOREFRESH_MODE;
    Command->CommandTarget = FMC_SDRAM_CMD_TARGET_BANK2;
    Command->AutoRefreshNumber = 4;
    Command->ModeRegisterDefinition = 0;
    /* Send the command */
    HAL_SDRAM_SendCommand(hsdram, Command, SDRAM_TIMEOUT);

    /* 设置sdram寄存器配置 */
    tmpr = (uint32_t)SDRAM_MODEREG_BURST_LENGTH_2        |
                   SDRAM_MODEREG_BURST_TYPE_SEQUENTIAL   |
                   SDRAM_MODEREG_CAS_LATENCY_3           |
                   SDRAM_MODEREG_OPERATING_MODE_STANDARD |
                   SDRAM_MODEREG_WRITEBURST_MODE_SINGLE;

    /* 配置命令：设置SDRAM寄存器 */
    Command->CommandMode = FMC_SDRAM_CMD_LOAD_MODE;
    Command->CommandTarget = FMC_SDRAM_CMD_TARGET_BANK2;
    Command->AutoRefreshNumber = 1;
    Command->ModeRegisterDefinition = tmpr;
    /* Send the command */
    HAL_SDRAM_SendCommand(hsdram, Command, SDRAM_TIMEOUT);

    HAL_SDRAM_ProgramRefreshRate(hsdram, REFRESH_COUNT); 
}


//void SDRAM_Enable_NAND_Disable(void)
//{
//    GPIO_InitTypeDef GPIO_InitStruct ={0};

//    __GPIOB_CLK_ENABLE();
//	__GPIOD_CLK_ENABLE();
//    __GPIOG_CLK_ENABLE();

//    HAL_GPIO_WritePin(GPIOG,GPIO_PIN_9,GPIO_PIN_SET);
//    HAL_GPIO_WritePin(GPIOB,GPIO_PIN_13,GPIO_PIN_SET);
//    HAL_GPIO_WritePin(GPIOD,GPIO_PIN_4,GPIO_PIN_SET);
//    HAL_GPIO_WritePin(GPIOD,GPIO_PIN_11,GPIO_PIN_RESET);
//    HAL_GPIO_WritePin(GPIOD,GPIO_PIN_12,GPIO_PIN_RESET);
//    HAL_GPIO_WritePin(GPIOD,GPIO_PIN_5,GPIO_PIN_SET);

//    GPIO_InitStruct.Pin = GPIO_PIN_9;
//    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
//    GPIO_InitStruct.Pull  = GPIO_PULLUP;
//    GPIO_InitStruct.Speed = GPIO_SPEED_MEDIUM;
//    HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

//    GPIO_InitStruct.Pin = GPIO_PIN_6|GPIO_PIN_4|GPIO_PIN_11|GPIO_PIN_12|GPIO_PIN_5;
//    GPIO_InitStruct.Pull  = GPIO_NOPULL;
//    HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);	     
//}

/**
  * @brief  以“字”为单位向sdram写入数据 
  * @param  pBuffer: 指向数据的指针 
  * @param  uwWriteAddress: 要写入的SDRAM内部地址
  * @param  uwBufferSize: 要写入数据大小
  * @retval None.
  */
void SDRAM_WriteBuffer(uint32_t* pBuffer, uint32_t uwWriteAddress, uint32_t uwBufferSize)
{
    __IO uint32_t write_pointer = (uint32_t)uwWriteAddress;

    /* 禁止写保护 */
    HAL_SDRAM_WriteProtection_Disable(&hsdram1);
    /* 检查SDRAM标志，等待至SDRAM空闲 */ 
    while(HAL_SDRAM_GetState(&hsdram1) != RESET)
    {
    }

    /* 循环写入数据 */
    for (; uwBufferSize != 0; uwBufferSize--) 
    {
        /* 发送数据到SDRAM */
        *(uint32_t *) (SDRAM_BANK_ADDR + write_pointer) = *pBuffer++;

        /* 地址自增*/
        write_pointer += 4;
    }
    
}

/**
  * @brief  从SDRAM中读取数据 
  * @param  pBuffer: 指向存储数据的buffer
  * @param  ReadAddress: 要读取数据的地十
  * @param  uwBufferSize: 要读取的数据大小
  * @retval None.
  */
void SDRAM_ReadBuffer(uint32_t* pBuffer, uint32_t uwReadAddress, uint32_t uwBufferSize)
{
    __IO uint32_t write_pointer = (uint32_t)uwReadAddress;


    /* 检查SDRAM标志，等待至SDRAM空闲 */  
    while ( HAL_SDRAM_GetState(&hsdram1) != RESET)
    {
    }

    /*读取数据 */
    for(; uwBufferSize != 0x00; uwBufferSize--)
    {
        *pBuffer++ = *(__IO uint32_t *)(SDRAM_BANK_ADDR + write_pointer );

        /* 地址自增*/
        write_pointer += 4;
    } 
}


/**
  * @brief  测试SDRAM是否正常 
  * @param  None
  * @retval 正常返回1，异常返回0
  */
uint8_t SDRAM_Test(void)
{
    /*写入数据计数器*/
    uint32_t counter=0;

    /* 8位的数据 */
    uint8_t ubWritedata_8b = 0, ubReaddata_8b = 0;  

    /* 16位的数据 */
    uint16_t uhWritedata_16b = 0, uhReaddata_16b = 0; 
	
	/* 32位的数据 */
    uint32_t uhWritedata_32b = 0, uhReaddata_32b = 0;     
    
    printf("test ");
    
    /*按8位格式读写数据，并校验*/

    /* 把SDRAM数据全部重置为0 ，SDRAM_SIZE是以8位为单位的 */
    for (counter = 0x00; counter < SDRAM_SIZE; counter++)
    {
        *(__IO uint8_t*) (SDRAM_BANK_ADDR + counter) = (uint8_t)0x0;
    }

    /* 向整个SDRAM写入数据  8位 */
    for (counter = 0; counter < SDRAM_SIZE; counter++)
    {
        *(__IO uint8_t*) (SDRAM_BANK_ADDR + counter) = (uint8_t)(ubWritedata_8b + counter);
    }

    /* 读取 SDRAM 数据并检测*/
    for(counter = 0; counter<SDRAM_SIZE;counter++ )
    {
        ubReaddata_8b = *(__IO uint8_t*)(SDRAM_BANK_ADDR + counter);  //从该地址读出数据

        if(ubReaddata_8b != (uint8_t)(ubWritedata_8b + counter))      //检测数据，若不相等，跳出函数,返回检测失败结果。
        {
          printf("8 error：%d",counter);
          return 0;
        }
    }

    /*按16位格式读写数据，并检测*/

    /* 把SDRAM数据全部重置为0 */
    for (counter = 0x00; counter < SDRAM_SIZE/2; counter++)
    {
        *(__IO uint16_t*) (SDRAM_BANK_ADDR + 2*counter) = (uint16_t)0x00;
    }

    /* 向整个SDRAM写入数据  16位 */
    for (counter = 0; counter < SDRAM_SIZE/2; counter++)
    {
        *(__IO uint16_t*) (SDRAM_BANK_ADDR + 2*counter) = (uint16_t)(uhWritedata_16b + counter);
    }

    /* 读取 SDRAM 数据并检测*/
    for(counter = 0; counter<SDRAM_SIZE/2;counter++ )
    {
        uhReaddata_16b = *(__IO uint16_t*)(SDRAM_BANK_ADDR + 2*counter);  //从该地址读出数据

        if(uhReaddata_16b != (uint16_t)(uhWritedata_16b + counter))      //检测数据，若不相等，跳出函数,返回检测失败结果。
        {
          printf("16 error：%d",counter);

          return 0;
        }
    }

     /*按32位格式读写数据，并检测*/

    /* 把SDRAM数据全部重置为0 */
    for (counter = 0x00; counter < SDRAM_SIZE/4; counter++)
    {
        *(__IO uint32_t*) (SDRAM_BANK_ADDR + 4*counter) = (uint32_t)0x00;
    }

    /* 向整个SDRAM写入数据  32位 */
    for (counter = 0; counter < SDRAM_SIZE/4; counter++)
    {
        *(__IO uint32_t*) (SDRAM_BANK_ADDR + 4*counter) = (uint32_t)(uhWritedata_32b + counter);
    }

    /* 读取 SDRAM 数据并检测*/
    for(counter = 0; counter<SDRAM_SIZE/4;counter++ )
    {
        uhReaddata_32b = *(__IO uint32_t*)(SDRAM_BANK_ADDR + 4*counter);  //从该地址读出数据

        if(uhReaddata_32b != (uint32_t)(uhWritedata_32b + counter))      //检测数据，若不相等，跳出函数,返回检测失败结果。
        {
            printf("32 error：%d",counter);

            return 0;
        }
    }	
  
    printf("success\r\n"); 
    /*检测正常，return 1 */
    return 1;
  

}

/*********************************************END OF FILE**********************/

