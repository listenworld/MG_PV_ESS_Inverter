#include "LCD.h"
#include "stdlib.h"
#include "LCD_font.h" 
#include "string.h"


//LCD的画笔颜色和背景色	   
u16 POINT_COLOR=0x0000;	//画笔颜色
u16 BACK_COLOR=0xFFFF;  //背景色 

//管理LCD重要参数
_lcd_dev lcddev;

//写寄存器函数 (基于 FMC 内存映射)
inline void LCD_WR_REG(u16 data)
{ 
	LCD_CMD_ADDR = data;
}

//写数据函数 (基于 FMC 内存映射)
inline void LCD_WR_DATA(u16 data)
{
	LCD_DATA_ADDR = data;
}

//写寄存器
void LCD_WriteReg(u16 LCD_Reg,u16 LCD_RegValue)
{	
	LCD_WR_REG(LCD_Reg);  
	LCD_WriteRAM(LCD_RegValue);	    		 
}   

//开始写GRAM
void LCD_WriteRAM_Prepare(void)
{
	LCD_WR_REG(lcddev.wramcmd);
} 

//LCD写GRAM
void LCD_WriteRAM(u16 RGB_Code)
{							    
	LCD_WR_DATA(RGB_Code);//写十六位GRAM
}

//当mdk -O1时间优化时需要设置
void opt_delay(u8 i)
{
	while(i--);
}

//LCD开启显示
void LCD_DisplayOn(void)
{					   
	LCD_WR_REG(0X29);	//开启显示
}	 

//LCD关闭显示
void LCD_DisplayOff(void)
{	   
	LCD_WR_REG(0X28);	//关闭显示
}   

//设置光标位置
void LCD_SetCursor(u16 Xpos, u16 Ypos)
{	 	    
    LCD_WR_REG(lcddev.setxcmd); 
    LCD_WR_DATA(Xpos>>8);LCD_WR_DATA(Xpos&0XFF); 
    LCD_WR_DATA(lcddev.width>>8);LCD_WR_DATA(lcddev.width&0XFF); 		
    LCD_WR_REG(lcddev.setycmd); 
    LCD_WR_DATA(Ypos>>8);LCD_WR_DATA(Ypos&0XFF); 
    LCD_WR_DATA(lcddev.height>>8);LCD_WR_DATA(lcddev.height&0XFF);	
} 		 
   
//画点
void LCD_DrawPoint(u16 x,u16 y)
{
	LCD_SetCursor(x,y);		//设置光标位置 
	LCD_WriteRAM_Prepare();	//开始写入GRAM
	LCD_WriteRAM(POINT_COLOR); 
}	 

//快速画点
void LCD_Fast_DrawPoint(u16 x,u16 y,u16 color)
{	   
    LCD_SetCursor(x,y); 	 
    LCD_WriteReg(lcddev.wramcmd,color);
}

//设置窗口
void LCD_Set_Window(u16 sx,u16 sy,u16 width,u16 height)
{    
	u16 twidth,theight;
	twidth=sx+width-1;
	theight=sy+height-1;

    LCD_WR_REG(lcddev.setxcmd); 
    LCD_WR_DATA(sx>>8); 
    LCD_WR_DATA(sx&0XFF);	 
    LCD_WR_DATA(twidth>>8); 
    LCD_WR_DATA(twidth&0XFF);  
    LCD_WR_REG(lcddev.setycmd); 
    LCD_WR_DATA(sy>>8); 
    LCD_WR_DATA(sy&0XFF); 
    LCD_WR_DATA(theight>>8); 
    LCD_WR_DATA(theight&0XFF); 
}

// 在文件开头声明DMA句柄（CubeMX生成的，去 main.c 或 dma.c 找实际名字）
extern DMA_HandleTypeDef hdma_memtomem_dma2_channel1;  // 根据CubeMX生成的名字修改

/**
 * @brief  通过FMC+DMA批量写入数据
 * @param  data : 像素数据缓冲区
 * @param  size : 数据字节数
 */
void LCD_WriteData_Buffer(const uint8_t *data, uint32_t size)
{
    if (size == 0 || data == NULL) return;
    
    // 步骤1: 发送写GRAM命令（告诉LCD准备接收数据）
    LCD_WriteRAM_Prepare();
    
    // 步骤2: 启动DMA传输
    // 源地址: data（像素数组）
    // 目标地址: &LCD_DATA_ADDR（FMC数据端口地址）
    // 传输数量: size/2（因为是16位传输）
    HAL_DMA_Start(&hdma_memtomem_dma2_channel1, 
                  (uint32_t)data,               // 源地址
                  (uint32_t)&LCD_DATA_ADDR,     // 目标地址
                  size / 2);                    // 传输次数
    
    // 步骤3: 等待传输完成
    while(HAL_DMA_GetState(&hdma_memtomem_dma2_channel1) != HAL_DMA_STATE_READY);
    
}



//dir:方向选择 	LCD_DIR_0 / LCD_DIR_180 / LCD_DIR_270 / LCD_DIR_90
void LCD_Display_Dir(u8 dir)
{
	current_lcd_dir = dir;
	if(dir==LCD_DIR_0||dir==LCD_DIR_180)		//竖屏
	{
        lcddev.dir=0;	//竖屏
        lcddev.width=LCD_PANEL_HEIGHT;   // 竖屏: 宽 = 面板高
        lcddev.height=LCD_PANEL_WIDTH;   // 竖屏: 高 = 面板宽

        lcddev.wramcmd=0X2C;
        lcddev.setxcmd=0X2A;
        lcddev.setycmd=0X2B;
		
       if(dir==LCD_DIR_0)
        {
            LCD_WR_REG(0x36); 
            LCD_WR_DATA((1<<3)|(0<<7)|(1<<6)|(0<<5));
        }else // LCD_DIR_90 横屏正常方向 (修改这里)
        {
            LCD_WR_REG(0x36); 
            LCD_WR_DATA((1<<3)|(1<<7)|(0<<6)|(0<<5)); 
        }
		
	}else if(dir==LCD_DIR_270||dir==LCD_DIR_90)
	{
        lcddev.dir=1;	//横屏
        lcddev.width=LCD_PANEL_WIDTH;   // 横屏: 宽 = 面板宽
        lcddev.height=LCD_PANEL_HEIGHT; // 横屏: 高 = 面板高

        lcddev.wramcmd=0X2C;
        lcddev.setxcmd=0X2A;
        lcddev.setycmd=0X2B; 

       if(dir==LCD_DIR_270)
        {
            LCD_WR_REG(0x36); 
            LCD_WR_DATA((1<<3)|(0<<7)|(0<<6)|(1<<5));
        }else // 3-90度旋转 (修改这里)
        {
            LCD_WR_REG(0x36); 
            LCD_WR_DATA((1<<3)|(1<<7)|(1<<6)|(1<<5)); 
        }
	}	

    //设置显示区域	
    LCD_WR_REG(lcddev.setxcmd); 
    LCD_WR_DATA(0);LCD_WR_DATA(0);
    LCD_WR_DATA((lcddev.width-1)>>8);LCD_WR_DATA((lcddev.width-1)&0XFF);
    LCD_WR_REG(lcddev.setycmd); 
    LCD_WR_DATA(0);LCD_WR_DATA(0);
    LCD_WR_DATA((lcddev.height-1)>>8);LCD_WR_DATA((lcddev.height-1)&0XFF);  
}	 

//初始化lcd (已移植到 HAL 及 FMC)
void LCD_Init(void)
{	
	HAL_Delay(50); 

	/* ================= 预关闭与放电 ================= */
    /* 在进行任何复位前，先发送关显和休眠指令，强制屏幕内部的高压电荷泵安全放电 */
    // LCD_WR_REG(0x28); // Display OFF (关闭显示)
    // LCD_WR_REG(0x10); // Sleep In (进入休眠)
    // HAL_Delay(50);    // 给屏幕 50ms 的放电时间

	// 
	//--- 打开背光 ---
    // (如果你在 CubeMX 里设了 User Label 叫 LCD_BLK)
    HAL_GPIO_WritePin(LCD_BLK_GPIO_PORT, LCD_BLK_PIN, GPIO_PIN_SET); 
    
    HAL_GPIO_WritePin(LCD_RESET_GPIO_PORT, LCD_RESET_PIN, GPIO_PIN_SET);
    HAL_Delay(1);
    HAL_GPIO_WritePin(LCD_RESET_GPIO_PORT, LCD_RESET_PIN, GPIO_PIN_RESET);
    HAL_Delay(10);
    HAL_GPIO_WritePin(LCD_RESET_GPIO_PORT, LCD_RESET_PIN, GPIO_PIN_SET);
    HAL_Delay(120);  

    //************* Start Initial Sequence **********//


	LCD_WR_REG(0xCF);
	LCD_WR_DATA(0x00);
	LCD_WR_DATA(0x89);
	LCD_WR_DATA(0X30);

	LCD_WR_REG(0xED);
	LCD_WR_DATA(0x67);
	LCD_WR_DATA(0x03);
	LCD_WR_DATA(0X12);
	LCD_WR_DATA(0X81);

	LCD_WR_REG(0xE8);
	LCD_WR_DATA(0x85);
	LCD_WR_DATA(0x01);
	LCD_WR_DATA(0x78);

	LCD_WR_REG(0xCB);
	LCD_WR_DATA(0x39);
	LCD_WR_DATA(0x2C);
	LCD_WR_DATA(0x00);
	LCD_WR_DATA(0x34);
	LCD_WR_DATA(0x02);

	LCD_WR_REG(0xF7);
	LCD_WR_DATA(0x20);

	LCD_WR_REG(0xEA);
	LCD_WR_DATA(0x00);
	LCD_WR_DATA(0x00);

	LCD_WR_REG(0xC0);
	LCD_WR_DATA(0x25);

	LCD_WR_REG(0xC1);
	LCD_WR_DATA(0x10);

	LCD_WR_REG(0xC5);
	LCD_WR_DATA(0x49);
	LCD_WR_DATA(0x4F);

	LCD_WR_REG(0xC7);
	LCD_WR_DATA(0xB0);

	LCD_WR_REG(0xB6); // Display Function Control
	LCD_WR_DATA(0x0A);
	LCD_WR_DATA(0x82);

	LCD_WR_REG(0x36);
	LCD_WR_DATA(0x48);

	LCD_WR_REG(0x3A);
	LCD_WR_DATA(0x55);

	LCD_WR_REG(0xF2);
	LCD_WR_DATA(0x00);

	LCD_WR_REG(0x26);
	LCD_WR_DATA(0x01);

	//Set Gamma
	LCD_WR_REG(0xE0);
	LCD_WR_DATA(0x0F);
	LCD_WR_DATA(0x27);
	LCD_WR_DATA(0x23);
	LCD_WR_DATA(0x0B);
	LCD_WR_DATA(0x0F);
	LCD_WR_DATA(0x05);
	LCD_WR_DATA(0x54);
	LCD_WR_DATA(0x74);
	LCD_WR_DATA(0x45);
	LCD_WR_DATA(0x0A);
	LCD_WR_DATA(0x17);
	LCD_WR_DATA(0x0A);
	LCD_WR_DATA(0x1C);
	LCD_WR_DATA(0x0E);
	LCD_WR_DATA(0x08);

	LCD_WR_REG(0XE1);
	LCD_WR_DATA(0x08);
	LCD_WR_DATA(0x1A);
	LCD_WR_DATA(0x1E);
	LCD_WR_DATA(0x03);
	LCD_WR_DATA(0x0F);
	LCD_WR_DATA(0x05);
	LCD_WR_DATA(0x2E);
	LCD_WR_DATA(0x25);
	LCD_WR_DATA(0x3B);
	LCD_WR_DATA(0x01);
	LCD_WR_DATA(0x06);
	LCD_WR_DATA(0x05);
	LCD_WR_DATA(0x25);
	LCD_WR_DATA(0x33);
	LCD_WR_DATA(0x0F);

	LCD_WR_REG(0x21);  //Interface Mode Control			
        
    LCD_WR_REG(0x11);  	
    HAL_Delay(120); 	

    LCD_WR_REG(0x29); 	
    
    LCD_Display_Dir(LCD_DEFAULT_DIR); // 使用宏定义默认方向
} 

//读LCD数据 (FMC读取)
u16 LCD_RD_DATA(void)
{										   
	return LCD_DATA_ADDR;
}

//读显示屏 ID
u16 LCD_Read_ID(u8 reg)
{
	LCD_WR_REG(reg);
	LCD_RD_DATA(); 				//dummy read 	
	LCD_RD_DATA();   	    	//读到0X00
	lcddev.id=LCD_RD_DATA();   	//读取								   
	lcddev.id<<=8;
	lcddev.id|=LCD_RD_DATA();  	//读取	
	return lcddev.id;
}

//读取个某点的颜色值	 
u16 LCD_ReadPoint(u16 x,u16 y)
{
 	u16 r,g,b;
	if(x>=lcddev.width||y>=lcddev.height)return 0;	//超过了范围,直接返回		   
	LCD_SetCursor(x,y);
	LCD_WR_REG(0X2E);     //9341/6804/3510/1963 发送读GRAM指令
	
    opt_delay(2);
 	r=LCD_RD_DATA();  	  //dummy READ 
	opt_delay(2);		   
 	r=LCD_RD_DATA();  	  //实际坐标颜色
	opt_delay(2);		   
	b=LCD_RD_DATA();      //读取蓝色值  	  

	g=r&0XFF;
	g<<=8;
	return (((r>>11)<<11)|((g>>10)<<5)|(b>>11));//需要公式转换一下
}		
  
//清屏函数
void LCD_Clear(u16 color)
{
	u32 index=0;      
	u32 totalpoint=lcddev.width;
	totalpoint*=lcddev.height; 			//得到总点数
	LCD_Set_Window(0, 0, lcddev.width, lcddev.height);
	LCD_WriteRAM_Prepare();     		//开始写入GRAM	  	  
	for(index=0;index<totalpoint;index++) LCD_WriteRAM(color);
}  

//在指定区域内填充指定颜色
void LCD_Fill(u16 sx,u16 sy,u16 ex,u16 ey,u16 color)
{          
	u16 i,j;
	u16 xlen=0;
    
    xlen=ex-sx+1;	 
    for(i=sy;i<=ey;i++)
    {
        LCD_SetCursor(sx,i);      				//设置光标位置 
        LCD_WriteRAM_Prepare();     			//开始写入GRAM	  
        for(j=0;j<xlen;j++)LCD_WriteRAM(color);	//设置光标位置 	    
    }
}  

//在指定区域内填充指定颜色块			 
void LCD_Color_Fill(u16 sx,u16 sy,u16 ex,u16 ey,u16 *color)
{  
	u16 height,width;
	u16 i,j;
	width=ex-sx+1; 			//得到填充的宽度
	height=ey-sy+1;			//高度
 	for(i=0;i<height;i++)
	{
 		LCD_SetCursor(sx,sy+i);   	//设置光标位置 
		LCD_WriteRAM_Prepare();     //开始写入GRAM
		for(j=0;j<width;j++)LCD_WriteRAM(color[i*width+j]);//写入数据 
	}  
}
//画点
void LCD_Draw_point(u16 x,u16 y,u16 color)
{
	LCD_SetCursor(x,y);		//设置光标位置 
	LCD_WriteRAM_Prepare();	//开始写入GRAM
	LCD_WriteRAM(color); 
}


//画线
void LCD_DrawLine(u16 x1, u16 y1, u16 x2, u16 y2)
{
	u16 t; 
	int xerr=0,yerr=0,delta_x,delta_y,distance; 
	int incx,incy,uRow,uCol; 
	delta_x=x2-x1; //计算坐标增量 
	delta_y=y2-y1; 
	uRow=x1; 
	uCol=y1; 
	if(delta_x>0)incx=1; //设置单步方向 
	else if(delta_x==0)incx=0;//垂直线 
	else {incx=-1;delta_x=-delta_x;} 
	if(delta_y>0)incy=1; 
	else if(delta_y==0)incy=0;//水平线 
	else{incy=-1;delta_y=-delta_y;} 
	if( delta_x>delta_y)distance=delta_x; //选取基本增量坐标轴 
	else distance=delta_y; 
	for(t=0;t<=distance+1;t++ )//画线输出 
	{  
		LCD_DrawPoint(uRow,uCol);//画点 
		xerr+=delta_x ; 
		yerr+=delta_y ; 
		if(xerr>distance) 
		{ 
			xerr-=distance; 
			uRow+=incx; 
		} 
		if(yerr>distance) 
		{ 
			yerr-=distance; 
			uCol+=incy; 
		} 
	}  
}    

//画矩形	  
void LCD_DrawRectangle(u16 x1, u16 y1, u16 x2, u16 y2)
{
	LCD_DrawLine(x1,y1,x2,y1);
	LCD_DrawLine(x1,y1,x1,y2);
	LCD_DrawLine(x1,y2,x2,y2);
	LCD_DrawLine(x2,y1,x2,y2);
}

//画圆
void LCD_Draw_Circle(u16 x0,u16 y0,u8 r)
{
	int a,b;
	int di;
	a=0;b=r;	  
	di=3-(r<<1);             //判断下个点位置的标志
	while(a<=b)
	{
		LCD_DrawPoint(x0+a,y0-b);             //5
 		LCD_DrawPoint(x0+b,y0-a);             //0           
		LCD_DrawPoint(x0+b,y0+a);             //4               
		LCD_DrawPoint(x0+a,y0+b);             //6 
		LCD_DrawPoint(x0-a,y0+b);             //1       
 		LCD_DrawPoint(x0-b,y0+a);             
		LCD_DrawPoint(x0-a,y0-b);             //2             
  	    LCD_DrawPoint(x0-b,y0-a);             //7     	         
		a++;
		//使用Bresenham算法画圆     
		if(di<0)di +=4*a+6;	  
		else
		{
			di+=10+4*(a-b);   
			b--;
		} 						    
	}
} 									  

//显示一个字符
void LCD_ShowChar(u16 x,u16 y,u8 num,u8 size,u8 mode)
{  							  
    u8 temp,t1,t;
	u16 y0=y;
	u8 csize=(size/8+((size%8)?1:0))*(size/2);		//得到字体一个字符对应点阵集所占的字节数	
 	num=num-' ';//得到偏移后的值
	for(t=0;t<csize;t++)
	{   
		if(size==12)temp=asc2_1206[num][t]; 	 	//调用1206字体
		else if(size==16)temp=asc2_1608[num][t];	//调用1608字体
		else if(size==24)temp=asc2_2412[num][t];	//调用2412字体
		else return;								//没有的字库
		for(t1=0;t1<8;t1++)
		{			    
			if(temp&0x80)LCD_Fast_DrawPoint(x,y,POINT_COLOR);
			else if(mode==0)LCD_Fast_DrawPoint(x,y,BACK_COLOR);
			temp<<=1;
			y++;
			if(y>=lcddev.height)return;		//超区域了
			if((y-y0)==size)
			{
				y=y0;
				x++;
				if(x>=lcddev.width)return;	//超区域了
				break;
			}
		}  	 
	}  	    	   	 	  
}   

//m^n函数
u32 LCD_Pow(u8 m,u8 n)
{
	u32 result=1;	 
	while(n--)result*=m;    
	return result;
}			 

//显示数字,高位为0,则不显示
void LCD_ShowNum(u16 x,u16 y,u32 num,u8 len,u8 size)
{         	
	u8 t,temp;
	u8 enshow=0;						   
	for(t=0;t<len;t++)
	{
		temp=(num/LCD_Pow(10,len-t-1))%10;
		if(enshow==0&&t<(len-1))
		{
			if(temp==0)
			{
				LCD_ShowChar(x+(size/2)*t,y,' ',size,0);
				continue;
			}else enshow=1; 
		}
	 	LCD_ShowChar(x+(size/2)*t,y,temp+'0',size,0); 
	}
} 

//显示数字,高位为0,还是显示
void LCD_ShowxNum(u16 x,u16 y,u32 num,u8 len,u8 size,u8 mode)
{  
	u8 t,temp;
	u8 enshow=0;						   
	for(t=0;t<len;t++)
	{
		temp=(num/LCD_Pow(10,len-t-1))%10;
		if(enshow==0&&t<(len-1))
		{
			if(temp==0)
			{
				if(mode&0X80)LCD_ShowChar(x+(size/2)*t,y,'0',size,mode&0X01);  
				else LCD_ShowChar(x+(size/2)*t,y,' ',size,mode&0X01);  
 				continue;
			}else enshow=1; 
		}
	 	LCD_ShowChar(x+(size/2)*t,y,temp+'0',size,mode&0X01); 
	}
} 

//显示字符串
void LCD_ShowString(u16 x,u16 y,u16 width,u16 height,u8 size,u8 *p)
{
	u8 x0=x;
	width+=x;
	height+=y;
    while((*p<='~')&&(*p>=' '))//判断是不是非法字符!
    {       
        if(x>=width){x=x0;y+=size;}
        if(y>=height)break;//退出
        LCD_ShowChar(x,y,*p,size,0);
        x+=size/2;
        p++;
    }
}

//汉字 16*16
void GUI_DrawFont16(u16 x, u16 y,u8 *s,u8 mode)
{
	u8 i,j;
	u16 k;
	u16 HZnum;
	u16 x0=x;
	HZnum=sizeof(tfont16)/sizeof(typFNT_GB16);	
			
	for (k=0;k<HZnum;k++) 
	{
	  if ((tfont16[k].Index[0]==*(s))&&(tfont16[k].Index[1]==*(s+1)))
	  { 	LCD_Set_Window(x,y,16,16);
				LCD_WriteRAM_Prepare();
		    for(i=0;i<16*2;i++)
		    {
				for(j=0;j<8;j++)
		    	{	
					if(!mode) 
					{
						if(tfont16[k].Msk[i]&(0x80>>j))	LCD_WriteRAM(POINT_COLOR);
						else LCD_WriteRAM(BACK_COLOR);
					}
					else
					{
						if(tfont16[k].Msk[i]&(0x80>>j))	LCD_DrawPoint(x,y);
						x++;
						if((x-x0)==16)
						{
							x=x0;
							y++;
							break;
						}
					}
				}
			}
		}				  	
		continue;
	}
	LCD_Set_Window(0,0,lcddev.width,lcddev.height);//恢复窗口为全屏  
} 

//汉字 24*24
void GUI_DrawFont24(u16 x, u16 y, u8 *s,u8 mode)
{
	u8 i,j;
	u16 k;
	u16 HZnum;
	u16 x0=x;
	HZnum=sizeof(tfont24)/sizeof(typFNT_GB24);	
		
	for (k=0;k<HZnum;k++) 
	{
        if ((tfont24[k].Index[0]==*(s))&&(tfont24[k].Index[1]==*(s+1)))
        { 	LCD_Set_Window(x,y,24,24);
                LCD_WriteRAM_Prepare();
            for(i=0;i<24*3;i++)
            {
                    for(j=0;j<8;j++)
                    {
                        if(!mode) 
                        {
                            if(tfont24[k].Msk[i]&(0x80>>j))	LCD_WriteRAM(POINT_COLOR);
                            else LCD_WriteRAM(BACK_COLOR);
                        }
                    else
                    {
                        if(tfont24[k].Msk[i]&(0x80>>j))	LCD_DrawPoint(x,y);
                        x++;
                        if((x-x0)==24)
                        {
                            x=x0;
                            y++;
                            break;
                        }
                    }
                }
            }
        }				  	
        continue;
    }
	LCD_Set_Window(0,0,lcddev.width,lcddev.height);
}

//汉字 32*32
void GUI_DrawFont32(u16 x, u16 y, u8 *s,u8 mode)
{
	u8 i,j;
	u16 k;
	u16 HZnum;
	u16 x0=x;
	HZnum=sizeof(tfont32)/sizeof(typFNT_GB32);	
	for (k=0;k<HZnum;k++) 
    {
        if ((tfont32[k].Index[0]==*(s))&&(tfont32[k].Index[1]==*(s+1)))
        { 	LCD_Set_Window(x,y,32,32);
                LCD_WriteRAM_Prepare();
            for(i=0;i<32*4;i++)
            {
                for(j=0;j<8;j++)
                {
                    if(!mode) 
                    {
                        if(tfont32[k].Msk[i]&(0x80>>j))	LCD_WriteRAM(POINT_COLOR);
                        else LCD_WriteRAM(BACK_COLOR);
                    }
                    else
                    {
                        if(tfont32[k].Msk[i]&(0x80>>j))	LCD_DrawPoint(x,y);
                        x++;
                        if((x-x0)==32)
                        {
                            x=x0;
                            y++;
                            break;
                        }
                    }
                }
            }
        }				  	
        continue; 
    }
	LCD_Set_Window(0,0,lcddev.width,lcddev.height);
} 

//显示汉字或者字符串
void Show_Str(u16 x, u16 y,u8 *str,u8 size,u8 mode)
{			
	u16 x0=x;							  	  
  	u8 bHz=0;     //字符或者中文 
    while(*str!=0)//数据未结束
    { 
        if(!bHz)
        {
			if(x>(lcddev.width-size/2)||y>(lcddev.height-size)) 
			return; 
	        if(*str>0x80)bHz=1;//中文 
	        else              //字符
	        {          
		        if(*str==0x0D)//换行符号
		        {         
		            y+=size;
		            x=x0;
		            str++; 
		        }  
		        else
				{
					if(size>=24)
					{ 						
					LCD_ShowChar(x,y,*str,24,mode);
					x+=12; //字符,为全字的一半 
					}
					else
					{
					LCD_ShowChar(x,y,*str,size,mode);
					x+=size/2; //字符,为全字的一半 
					}
				} 
				str++; 
	        }
        }else//中文 
        {   
            if(x>(lcddev.width-size)||y>(lcddev.height-size)) 
            return;  
            bHz=0;   
            if(size==32)
            GUI_DrawFont32(x,y,str,mode);	 	
            else if(size==24)
            GUI_DrawFont24(x,y,str,mode);	
            else
            GUI_DrawFont16(x,y,str,mode);
                
            str+=2; 
            x+=size;//下一个汉字偏移	    
        }						 
    }   
}

//显示40*40图片
void Gui_Drawbmp16(u16 x,u16 y,const unsigned char *p) 
{
  	int i; 
	unsigned char picH,picL; 
	LCD_Set_Window(x,y,40,40);
	LCD_WriteRAM_Prepare();	
	
    for(i=0;i<40*40;i++)
	{	
	 	picL=*(p+i*2);	//数据低位在前
		picH=*(p+i*2+1);				
		LCD_WriteRAM(picH<<8|picL);  						
	}	
	LCD_Set_Window(0,0,lcddev.width,lcddev.height);//恢复显示窗口为全屏	
}

//显示100*100图片
void Gui_Drawbmp16_100(u16 x,u16 y,const unsigned char *p) 
{
  	int i; 
	unsigned char picH,picL; 
	LCD_Set_Window(x,y,100,100);
	LCD_WriteRAM_Prepare();	
	
    for(i=0;i<100*100;i++)
	{	
	 	picL=*(p+i*2);	//数据低位在前
		picH=*(p+i*2+1);				
		LCD_WriteRAM(picH<<8|picL);  						
	}	
	LCD_Set_Window(0,0,lcddev.width,lcddev.height);//恢复显示窗口为全屏	
}

//居中显示
void Gui_StrCenter(u16 x, u16 y, u8 *str,u8 size,u8 mode)
{
	u16 x1;
	u16 len=strlen((const char *)str);
	if(size>16)
	{
		x1=(lcddev.width-len*(size/2))/2;
	}else
	{
		x1=(lcddev.width-len*8)/2;
	}
	Show_Str(x+x1,y,str,size,mode);
} 

void Load_Drow_Dialog(void)
{
	LCD_Clear(WHITE);//清屏   
 	POINT_COLOR=BLUE;//设置字体为蓝色
	BACK_COLOR=WHITE;
	LCD_ShowString(lcddev.width-24,0,200,16,16,(uint8_t *)"RST");  //显示清屏区域
    POINT_COLOR=RED;//设置画笔蓝色 
}

//画水平线
void gui_draw_hline(u16 x0,u16 y0,u16 len,u16 color)
{
	if(len==0)return;
	LCD_Fill(x0,y0,x0+len-1,y0,color);	
}

//画实心圆
void gui_fill_circle(u16 x0,u16 y0,u16 r,u16 color)
{											  
	u32 i;
	u32 imax = ((u32)r*707)/1000+1;
	u32 sqmax = (u32)r*(u32)r+(u32)r/2;
	u32 x=r;
	gui_draw_hline(x0-r,y0,2*r,color);
	for (i=1;i<=imax;i++) 
	{
		if ((i*i+x*x)>sqmax)
		{
 			if (x>imax) 
			{
				gui_draw_hline (x0-i+1,y0+x,2*(i-1),color);
				gui_draw_hline (x0-i+1,y0-x,2*(i-1),color);
			}
			x--;
		}
		gui_draw_hline(x0-x,y0+i,2*x,color);
		gui_draw_hline(x0-x,y0-i,2*x,color);
	}
}  

//画一条粗线
void lcd_draw_bline(u16 x1, u16 y1, u16 x2, u16 y2,u8 size,u16 color)
{
	u16 t; 
	int xerr=0,yerr=0,delta_x,delta_y,distance; 
	int incx,incy,uRow,uCol; 
	if(x1<size|| x2<size||y1<size|| y2<size)return; 
	delta_x=x2-x1; //计算坐标增量 
	delta_y=y2-y1; 
	uRow=x1; 
	uCol=y1; 
	if(delta_x>0)incx=1; //设置单步方向 
	else if(delta_x==0)incx=0;//垂直线 
	else {incx=-1;delta_x=-delta_x;} 
	if(delta_y>0)incy=1; 
	else if(delta_y==0)incy=0;//水平线 
	else{incy=-1;delta_y=-delta_y;} 
	if( delta_x>delta_y)distance=delta_x; //选取基本增量坐标轴 
	else distance=delta_y; 
	for(t=0;t<=distance+1;t++ )//画线输出 
	{  
		gui_fill_circle(uRow,uCol,size,color);//画点 
		xerr+=delta_x ; 
		yerr+=delta_y ; 
		if(xerr>distance) 
		{ 
			xerr-=distance; 
			uRow+=incx; 
		} 
		if(yerr>distance) 
		{ 
			yerr-=distance; 
			uCol+=incy; 
		} 
	}  
}
// ============================================================================
// lvgl 封装函数 
// ============================================================================
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim6;

void lvgl_turn_on(void)
{
	/*-----------------------------初始化背光PWM-----------------------------*/
		HAL_TIM_PWM_Start(&htim2,TIM_CHANNEL_4);
  __HAL_TIM_SetCompare(&htim2,TIM_CHANNEL_4,4000);          //0-8500
	/*-----------------------------初始化驱动芯片和lvgl-----------------------------*/
	FT6336_Init();
	lv_init();
  lv_port_disp_init();
  lv_port_indev_init();
	user_chart2_create();
}




// ============================================================================
// TouchGFX 驱动对接函数 (如果需要对接 TouchGFX，请保留；否则可删)
// ============================================================================
#ifdef __cplusplus
extern "C" {
#endif

void touchgfxDisplayDriverTransmitBlock(const uint8_t* pixels, uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
    LCD_Set_Window(x, y, w, h);
    uint16_t* ptr = (uint16_t*)pixels;
    uint32_t count = (uint32_t)w * h;
    while (count--) {
        LCD_DATA_ADDR = *ptr++;
    }
}

int touchgfxDisplayDriverTransmitActive() {
    return 0;
}

int touchgfxDisplayDriverShouldTransferBlock() {
    return 1;
}

#ifdef __cplusplus
}
#endif
