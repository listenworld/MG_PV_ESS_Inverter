#ifndef __LCD_H
#define __LCD_H		

#include "main.h"               // Device header
#include "ctp.h"              
#include "user_update.h"
#include "lvgl.h"
#include "lv_port_disp_template.h"
#include "lv_port_indev.h"


// 数据类型宏定义兼容
typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;

/////////////////////////////////////用户配置区///////////////////////////////////	 

//=============================================================================
// LCD 物理分辨率配置 (根据实际使用的LCD面板修改)
//=============================================================================
#define LCD_PANEL_WIDTH     320     // LCD 面板物理宽度 (像素)
#define LCD_PANEL_HEIGHT    240     // LCD 面板物理高度 (像素)

//=============================================================================
// 显示方向定义 (用于 LCD_Display_Dir() 和 LCD_DEFAULT_DIR)
//=============================================================================
#define LCD_DIR_0           0   // 0°旋转   (竖屏, 不旋转)
#define LCD_DIR_180         1   // 180°旋转 (竖屏, 倒转)
#define LCD_DIR_270         2   // 270°旋转 (横屏, 倒转)
#define LCD_DIR_90          3   // 90°旋转  (横屏, 默认)

// 默认显示方向 (可选值: LCD_DIR_0 / LCD_DIR_90 / LCD_DIR_180 / LCD_DIR_270)
#define LCD_DEFAULT_DIR     LCD_DIR_90      // 默认横屏 90° 旋转

//=============================================================================
// FMC 硬件映射地址配置 (STM32G474 + Bank1 NE1 + RS接A17)
//=============================================================================
#define LCD_BASE        ((uint32_t)0x60000000)
#define LCD_CMD_ADDR    (*(volatile uint16_t *)(LCD_BASE))
#define LCD_DATA_ADDR   (*(volatile uint16_t *)(LCD_BASE + 0x40000))

//=============================================================================
// LCD 复位引脚宏定义 (修改此处即可更改复位引脚，无需修改.c文件)
// 默认使用 CubeMX 生成的 LCD_RES 命名，如需更换引脚只需修改对应的 GPIO_Port 和 Pin
// 例如：将 LCD_RES_GPIO_Port 替换为 GPIOC, LCD_RES_Pin 替换为 GPIO_PIN_0
//=============================================================================
#define LCD_RESET_GPIO_PORT     GPIOD
#define LCD_RESET_PIN           GPIO_PIN_11

//=============================================================================
// LCD 背光引脚宏定义 (修改此处即可更改背光引脚，无需修改.c文件)
//=============================================================================
#define LCD_BLK_GPIO_PORT       GPIOB       // <--- 请改成你实际接背光的 PORT (如 GPIOA, GPIOB等)
#define LCD_BLK_PIN             GPIO_PIN_11 // <--- 请改成你实际接背光的 PIN
	 
//LCD重要参数集
typedef struct  
{										    
	u16 width;			//LCD 宽度
	u16 height;			//LCD 高度
	u16 id;				//LCD ID
	u8  dir;			//横屏还是竖屏控制：0，竖屏；1，横屏。	
	u16	wramcmd;		//开始写gram指令
	u16 setxcmd;		//设置x坐标指令
	u16  setycmd;		//设置y坐标指令	 
}_lcd_dev; 	  

//LCD参数
extern _lcd_dev lcddev;	//管理LCD重要参数
//LCD的画笔颜色和背景色	   
extern u16  POINT_COLOR;//默认红色    
extern u16  BACK_COLOR; //背景颜色.默认为白色

//画笔颜色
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
#define BROWN 			 0XBC40 //棕色
#define BRRED 			 0XFC07 //棕红色
#define GRAY  			 0X8430 //灰色
//GUI颜色
#define DARKBLUE      	 0X01CF	//深蓝色
#define LIGHTBLUE      	 0X7D7C	//浅蓝色  
#define GRAYBLUE       	 0X5458 //灰蓝色 
#define LIGHTGREEN     	 0X841F //浅绿色 
#define LGRAY 			 0XC618 //浅灰色(PANNEL),窗体背景色
#define LGRAYBLUE        0XA651 //浅灰蓝色(中间层颜色)
#define LBBLUE           0X2B12 //浅棕蓝色(选择条目的反色)
	    															  
void LCD_Init(void);													   	//初始化
void LCD_DisplayOn(void);													//开显示
void LCD_DisplayOff(void);													//关显示
void LCD_Clear(u16 Color);	 												//清屏
void LCD_SetCursor(u16 Xpos, u16 Ypos);										//设置光标
void LCD_DrawPoint(u16 x,u16 y);											//画点
void LCD_Draw_point(u16 x,u16 y,u16 color);           
void LCD_Fast_DrawPoint(u16 x,u16 y,u16 color);								//快速画点
void LCD_Draw_Circle(u16 x0,u16 y0,u8 r);						 			//画圆
void LCD_DrawLine(u16 x1, u16 y1, u16 x2, u16 y2);							//画线
void LCD_DrawRectangle(u16 x1, u16 y1, u16 x2, u16 y2);		   				//画矩形
void LCD_Fill(u16 sx,u16 sy,u16 ex,u16 ey,u16 color);		   				//填充单色
void LCD_Color_Fill(u16 sx,u16 sy,u16 ex,u16 ey,u16 *color);				//填充指定颜色
void LCD_ShowChar(u16 x,u16 y,u8 num,u8 size,u8 mode);						//显示一个字符
void LCD_ShowNum(u16 x,u16 y,u32 num,u8 len,u8 size);  						//显示一个数字
void LCD_ShowxNum(u16 x,u16 y,u32 num,u8 len,u8 size,u8 mode);				//显示 数字
void LCD_ShowString(u16 x,u16 y,u16 width,u16 height,u8 size,u8 *p);		//显示一个字符串,12/16字体

void LCD_WriteReg(u16 LCD_Reg, u16 LCD_RegValue);
void LCD_WriteRAM_Prepare(void);
void LCD_WriteRAM(u16 RGB_Code);
void Load_Drow_Dialog(void);
void LCD_Set_Window(u16 sx,u16 sy,u16 width,u16 height);	//设置窗口				
void Show_Str(u16 x, u16 y,u8 *str,u8 size,u8 mode);//显示中文

void Gui_Drawbmp16(u16 x,u16 y,const unsigned char *p); //显示40*40 图片
void Gui_Drawbmp16_100(u16 x,u16 y,const unsigned char *p);

void Gui_StrCenter(u16 x, u16 y,u8 *str,u8 size,u8 mode);//居中显示
void LCD_Display_Dir(u8 dir); //设置LCD显示方向
void lcd_draw_bline(u16 x1, u16 y1, u16 x2, u16 y2,u8 size,u16 color);//画一条粗线
void gui_fill_circle(u16 x0,u16 y0,u16 r,u16 color);//画实心圆
void gui_draw_hline(u16 x0,u16 y0,u16 len,u16 color);//画水平线
u16 LCD_Read_ID(u8 reg);//读ID
u16 LCD_ReadPoint(u16 x,u16 y);//读取指定坐标颜色

void LCD_WR_REG(u16 data);
void LCD_WR_DATA(u16 data);


extern uint8_t current_lcd_dir; // 记录当前LCD的精确旋转方向

//显示图片   x,y起始坐标     length，width长宽
void Gui_Image(u16 x,u16 y,u16 length,u16 width,const unsigned char *p) ;
void Show_Picture(void);
void Show_Picture1(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t addr);

void lvgl_turn_on(void);
#endif

