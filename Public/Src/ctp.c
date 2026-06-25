#include "ctp.h"
#include "string.h"
#include "Touch.h"
#include "LCD.h"

uint8_t current_lcd_dir = LCD_DEFAULT_DIR;
// �� FT6336 д��Ĵ�������
uint8_t FT6336_WR_Reg(uint16_t reg, uint8_t *buf, uint8_t len)
{
    // ���� HAL ��� I2C �ڴ�д����
    // �Զ�����: Start -> �豸��ַ -> �Ĵ�����ַ -> �������� -> Stop
    if (HAL_I2C_Mem_Write(&hi2c4, FT_DEV_ADDR, reg, I2C_MEMADD_SIZE_8BIT, buf, len, 100) == HAL_OK)
    {
        return 0; // д��ɹ�
    }
    return 1; // д��ʧ��
}

// �� FT6336 ��ȡ�Ĵ�������
void FT6336_RD_Reg(uint16_t reg, uint8_t *buf, uint8_t len)
{
    // ���� HAL ��� I2C �ڴ������
    // �Զ�����: Start -> �豸��ַ(д) -> �Ĵ�����ַ -> ReStart -> �豸��ַ(��) -> ��ȡ���� -> Stop
    HAL_I2C_Mem_Read(&hi2c4, FT_DEV_ADDR, reg, I2C_MEMADD_SIZE_8BIT, buf, len, 100);
}

// ��ʼ�� FT6336 ����оƬ
void FT6336_Init(void)
{
    FT_RST(0); // Ӳ����λ����
    HAL_Delay(20);                  
    FT_RST(1); // �ͷŸ�λ                     
    HAL_Delay(50); // �ȴ�оƬ�������ȶ�                 
}

// ����ɨ�躯��
uint8_t FT6336_Scan(uint8_t mode)
{
    uint8_t finger_info = 0;
    uint8_t buf[4];
    uint8_t res = 0;
    static uint8_t t = 0;                
    
    t++;
    if ((t % 10) == 0 || t < 10)    
    {
        // ��ȡ��ǰ���µĴ���������
        FT6336_RD_Reg(FT_REG_NUM_FINGER, &finger_info, 1); 
        
        // �����⵽�д����� (1-5����)
        if ((finger_info & 0XF) && ((finger_info & 0XF) < 6))
        {
           // ��ȡ��һ������������� (������ȡ4���ֽ�)
            FT6336_RD_Reg(FT_TP1_REG, buf, 4);
            
            // 1. ��ȡ������������ԭʼ��������
            uint16_t raw_x = ((uint16_t)(buf[0] & 0X0F) << 8) | buf[1];
            uint16_t raw_y = ((uint16_t)(buf[2] & 0X0F) << 8) | buf[3];
            
            // 2. �����������ֱ��ʣ����ݲ�һ��̱���X��������Y��
            uint16_t TOUCH_MAX_X = LCD_PANEL_HEIGHT; 
            uint16_t TOUCH_MAX_Y = LCD_PANEL_WIDTH; 

            // 3. ������Ļ��ǰ�ľ�ȷ��ת�Ƕȣ�Ӧ�þ�����תӳ��
            switch(current_lcd_dir)
            {
                case LCD_DIR_0:   // 0�� ���� (����)
                    tp_dev.x[0] = raw_x;
                    tp_dev.y[0] = raw_y;
                    break;
                    
                case LCD_DIR_90:  // 90�� ���� (Ҳ������֮ǰ��Ĭ��ģʽ)
                    tp_dev.x[0] = TOUCH_MAX_Y - raw_y;
                    tp_dev.y[0] = raw_x;
                    break;
                    
                case LCD_DIR_180: // 180�� ���� (��ת)
                    tp_dev.x[0] = TOUCH_MAX_X - raw_x;
                    tp_dev.y[0] = TOUCH_MAX_Y - raw_y;
                    break;
                    
                case LCD_DIR_270: // 270�� ���� (��ת)
                    tp_dev.x[0] = raw_y;
                    tp_dev.y[0] = TOUCH_MAX_X - raw_x;
                    break;
            }
            
            // ���´���״̬���
            tp_dev.sta = TP_PRES_DOWN | TP_CATH_PRES; 
            res = 1;
        }
        else
        {
            // �����ָ�뿪����������¡���־λ
            tp_dev.sta &= ~(TP_PRES_DOWN); 
        }
    }
    return res;
}
