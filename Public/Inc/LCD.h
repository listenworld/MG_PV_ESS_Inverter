#ifndef __LCD_H
#define __LCD_H		

#include "stm32g4xx_hal.h"               // Device header
#include "lvgl.h"
#include "lv_port_disp_template.h"
#include "lv_port_indev.h"
#include "user_update.h"
#include "ctp.h"



// �������ͺ궨�����
typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;

/////////////////////////////////////�û�������///////////////////////////////////	 

//=============================================================================
// LCD �����ֱ������� (����ʵ��ʹ�õ�LCD����޸�)
//=============================================================================
#define LCD_PANEL_WIDTH     320     // LCD ����������� (����)
#define LCD_PANEL_HEIGHT    240     // LCD ��������߶� (����)

//=============================================================================
// ��ʾ������ (���� LCD_Display_Dir() �� LCD_DEFAULT_DIR)
//=============================================================================
#define LCD_DIR_0           0   // 0����ת   (����, ����ת)
#define LCD_DIR_180         1   // 180����ת (����, ��ת)
#define LCD_DIR_270         2   // 270����ת (����, ��ת)
#define LCD_DIR_90          3   // 90����ת  (����, Ĭ��)

// Ĭ����ʾ���� (��ѡֵ: LCD_DIR_0 / LCD_DIR_90 / LCD_DIR_180 / LCD_DIR_270)
#define LCD_DEFAULT_DIR     LCD_DIR_90      // Ĭ�Ϻ��� 90�� ��ת

//=============================================================================
// FMC Ӳ��ӳ���ַ���� (STM32G474 + Bank1 NE1 + RS��A17)
//=============================================================================
#define LCD_BASE        ((uint32_t)0x60000000)
#define LCD_CMD_ADDR    (*(volatile uint16_t *)(LCD_BASE))
#define LCD_DATA_ADDR   (*(volatile uint16_t *)(LCD_BASE + 0x40000))

//=============================================================================
// LCD ��λ���ź궨�� (�޸Ĵ˴����ɸ��ĸ�λ���ţ������޸�.c�ļ�)
// Ĭ��ʹ�� CubeMX ���ɵ� LCD_RES �����������������ֻ���޸Ķ�Ӧ�� GPIO_Port �� Pin
// ���磺�� LCD_RES_GPIO_Port �滻Ϊ GPIOC, LCD_RES_Pin �滻Ϊ GPIO_PIN_0
//=============================================================================
#define LCD_RESET_GPIO_PORT     GPIOD
#define LCD_RESET_PIN           GPIO_PIN_11

//=============================================================================
// LCD �������ź궨�� (�޸Ĵ˴����ɸ��ı������ţ������޸�.c�ļ�)
//=============================================================================
#define LCD_BLK_GPIO_PORT       GPIOB       // <--- ��ĳ���ʵ�ʽӱ���� PORT (�� GPIOA, GPIOB��)
#define LCD_BLK_PIN             GPIO_PIN_11 // <--- ��ĳ���ʵ�ʽӱ���� PIN
	 
//LCD��Ҫ������
typedef struct  
{										    
	u16 width;			//LCD ����
	u16 height;			//LCD �߶�
	u16 id;				//LCD ID
	u8  dir;			//���������������ƣ�0��������1��������	
	u16	wramcmd;		//��ʼдgramָ��
	u16 setxcmd;		//����x����ָ��
	u16  setycmd;		//����y����ָ��	 
}_lcd_dev; 	  

//LCD����
extern _lcd_dev lcddev;	//����LCD��Ҫ����
//LCD�Ļ�����ɫ�ͱ���ɫ	   
extern u16  POINT_COLOR;//Ĭ�Ϻ�ɫ    
extern u16  BACK_COLOR; //������ɫ.Ĭ��Ϊ��ɫ

//������ɫ
#define WHITE         	 0xFFFF
#define BLACK         	 0x0000	  
#define BLUE         	 0x001F  
#define BRED             0XF81F
#define GRED 			 0XFFE0
#define GBLUE			 0X07FF
#define RED           	 0xF800
#define MAGENTA       	 0xF81F
#define GREEN         	 0x07E0
#define CYAN          	 0x7FFF
#define YELLOW        	 0xFFE0
#define BROWN 			 0XBC40 //��ɫ
#define BRRED 			 0XFC07 //�غ�ɫ
#define GRAY  			 0X8430 //��ɫ
//GUI��ɫ
#define DARKBLUE      	 0X01CF	//����ɫ
#define LIGHTBLUE      	 0X7D7C	//ǳ��ɫ  
#define GRAYBLUE       	 0X5458 //����ɫ 
#define LIGHTGREEN     	 0X841F //ǳ��ɫ 
#define LGRAY 			 0XC618 //ǳ��ɫ(PANNEL),���屳��ɫ
#define LGRAYBLUE        0XA651 //ǳ����ɫ(�м����ɫ)
#define LBBLUE           0X2B12 //ǳ����ɫ(ѡ����Ŀ�ķ�ɫ)
	    															  
void LCD_Init(void);													   	//��ʼ��
void LCD_DisplayOn(void);													//����ʾ
void LCD_DisplayOff(void);													//����ʾ
void LCD_Clear(u16 Color);	 												//����
void LCD_SetCursor(u16 Xpos, u16 Ypos);										//���ù��
void LCD_DrawPoint(u16 x,u16 y);											//����
void LCD_Draw_point(u16 x,u16 y,u16 color);           
void LCD_Fast_DrawPoint(u16 x,u16 y,u16 color);								//���ٻ���
void LCD_Draw_Circle(u16 x0,u16 y0,u8 r);						 			//��Բ
void LCD_DrawLine(u16 x1, u16 y1, u16 x2, u16 y2);							//����
void LCD_DrawRectangle(u16 x1, u16 y1, u16 x2, u16 y2);		   				//������
void LCD_Fill(u16 sx,u16 sy,u16 ex,u16 ey,u16 color);		   				//��䵥ɫ
void LCD_Color_Fill(u16 sx,u16 sy,u16 ex,u16 ey,u16 *color);				//���ָ����ɫ
void LCD_ShowChar(u16 x,u16 y,u8 num,u8 size,u8 mode);						//��ʾһ���ַ�
void LCD_ShowNum(u16 x,u16 y,u32 num,u8 len,u8 size);  						//��ʾһ������
void LCD_ShowxNum(u16 x,u16 y,u32 num,u8 len,u8 size,u8 mode);				//��ʾ ����
void LCD_ShowString(u16 x,u16 y,u16 width,u16 height,u8 size,u8 *p);		//��ʾһ���ַ���,12/16����


void LCD_WriteReg(u16 LCD_Reg, u16 LCD_RegValue);
void LCD_WriteRAM_Prepare(void);
void LCD_WriteRAM(u16 RGB_Code);
void Load_Drow_Dialog(void);
void LCD_Set_Window(u16 sx,u16 sy,u16 width,u16 height);	//���ô���				
void Show_Str(u16 x, u16 y,u8 *str,u8 size,u8 mode);//��ʾ����
void LCD_WriteData_Buffer(const uint8_t *data, uint32_t size);

void Gui_Drawbmp16(u16 x,u16 y,const unsigned char *p); //��ʾ40*40 ͼƬ
void Gui_Drawbmp16_100(u16 x,u16 y,const unsigned char *p);

void Gui_StrCenter(u16 x, u16 y,u8 *str,u8 size,u8 mode);//������ʾ
void LCD_Display_Dir(u8 dir); //����LCD��ʾ����
void lcd_draw_bline(u16 x1, u16 y1, u16 x2, u16 y2,u8 size,u16 color);//��һ������
void gui_fill_circle(u16 x0,u16 y0,u16 r,u16 color);//��ʵ��Բ
void gui_draw_hline(u16 x0,u16 y0,u16 len,u16 color);//��ˮƽ��
u16 LCD_Read_ID(u8 reg);//��ID
u16 LCD_ReadPoint(u16 x,u16 y);//��ȡָ��������ɫ

void LCD_WR_REG(u16 data);
void LCD_WR_DATA(u16 data);

void lvgl_turn_on(void);
extern uint8_t current_lcd_dir; // ��¼��ǰLCD�ľ�ȷ��ת����

#endif
