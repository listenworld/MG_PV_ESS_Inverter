#include "ctp.h"
#include "string.h"
#include "Touch.h"
#include "LCD.h"

uint8_t current_lcd_dir = LCD_DEFAULT_DIR;

static volatile uint8_t i2c4_dma_ready = 0;

void HAL_I2C_MemRxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    if (hi2c == &hi2c4) {
        i2c4_dma_ready = 1;
    }
}

void HAL_I2C_MemTxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    if (hi2c == &hi2c4) {
        i2c4_dma_ready = 1;
    }
}

// 如果DMA出错也要处理，防止死等
void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c)
{
    if (hi2c == &hi2c4) {
        i2c4_dma_ready = 1; // 同样置位，让主循环退出等待
    }
}

// 向 FT6336 写入寄存器数据
uint8_t FT6336_WR_Reg(uint16_t reg, uint8_t *buf, uint8_t len)
{
    i2c4_dma_ready = 0;  // 清除标志
    
    if (HAL_I2C_Mem_Write_DMA(&hi2c4, FT_DEV_ADDR, reg, I2C_MEMADD_SIZE_8BIT, buf, len) != HAL_OK)
    {
        return 1; // DMA启动失败
    }
    
    // 等待DMA传输完成（建议加超时防止意外卡死）
    uint32_t timeout = 10; // 10ms超时
    while (i2c4_dma_ready == 0)
    {
        if (--timeout == 0) return 2; // 超时返回
        HAL_Delay(1);
    }
    return 0; // 成功
}

// 4. 修改后的读寄存器函数
uint8_t FT6336_RD_Reg(uint16_t reg, uint8_t *buf, uint8_t len)
{
    i2c4_dma_ready = 0;  // 清除标志
    
    if (HAL_I2C_Mem_Read_DMA(&hi2c4, FT_DEV_ADDR, reg, I2C_MEMADD_SIZE_8BIT, buf, len) != HAL_OK)
    {
        return 1; // DMA启动失败
    }
    
    // 等待DMA读完，buf里的数据才真正有效
    uint8_t timeout = 10;
    while (i2c4_dma_ready == 0)
    {
        if (--timeout == 0) return 2;
        HAL_Delay(1);
    }
    return 0; // 成功，buf 数据现已可用
}
// 初始化 FT6336 触摸芯片
void FT6336_Init(void)
{
    FT_RST(0); // 硬件复位拉低
    HAL_Delay(20);                  
    FT_RST(1); // 释放复位                     
    HAL_Delay(50); // 等待芯片启动并稳定                 
}

// 触摸扫描函数
uint8_t FT6336_Scan(uint8_t mode)
{
    uint8_t finger_info = 0;
    uint8_t buf[4];
    uint8_t res = 0;
    static uint8_t t = 0;                
    
    t++;
    if ((t % 10) == 0 || t < 10)    
    {
        // 读取当前按下的触摸点数量
        FT6336_RD_Reg(FT_REG_NUM_FINGER, &finger_info, 1); 
        
        // 如果检测到有触摸点 (1-5个点)
        if ((finger_info & 0XF) && ((finger_info & 0XF) < 6))
        {
           // 读取第一个点的坐标数据 (连续读取4个字节)
            FT6336_RD_Reg(FT_TP1_REG, buf, 4);
            
            // 1. 获取物理触摸屏的原始坐标数据
            uint16_t raw_x = ((uint16_t)(buf[0] & 0X0F) << 8) | buf[1];
            uint16_t raw_y = ((uint16_t)(buf[2] & 0X0F) << 8) | buf[3];
            
            // 2. 物理面板的最大分辨率（电容层一般短边是X，长边是Y）
            uint16_t TOUCH_MAX_X = LCD_PANEL_HEIGHT; 
            uint16_t TOUCH_MAX_Y = LCD_PANEL_WIDTH; 

            // 3. 根据屏幕当前的精确旋转角度，应用矩阵旋转映射
            switch(current_lcd_dir)
            {
                case LCD_DIR_0:   // 0度 竖屏 (正向)
                    tp_dev.x[0] = raw_x;
                    tp_dev.y[0] = raw_y;
                    break;
                    
                case LCD_DIR_90:  // 90度 横屏 (也就是你之前的默认模式)
                    tp_dev.x[0] = TOUCH_MAX_Y - raw_y;
                    tp_dev.y[0] = raw_x;
                    break;
                    
                case LCD_DIR_180: // 180度 竖屏 (倒转)
                    tp_dev.x[0] = TOUCH_MAX_X - raw_x;
                    tp_dev.y[0] = TOUCH_MAX_Y - raw_y;
                    break;
                    
                case LCD_DIR_270: // 270度 横屏 (倒转)
                    tp_dev.x[0] = raw_y;
                    tp_dev.y[0] = TOUCH_MAX_X - raw_x;
                    break;
            }
            
            // 更新触摸状态标记
            tp_dev.sta = TP_PRES_DOWN | TP_CATH_PRES; 
            res = 1;
        }
        else
        {
            // 如果手指离开，清除“按下”标志位
            tp_dev.sta &= ~(TP_PRES_DOWN); 
        }
    }
    return res;
}
