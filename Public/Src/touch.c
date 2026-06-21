#include "touch.h" 
#include "lcd.h"
#include "stdlib.h"
#include "math.h"

uint8_t dummy_io = 0; // ���ͷ�ļ�����������ʹ��

// ��ʼ�������ṹ��
_m_tp_dev tp_dev=
{
	TP_Init,
	TP_Scan,
	TP_Adjust,
	{0}, // x�����ʼ��
	{0}, // y�����ʼ��
	0,
	0,
	0,
	0,	  	 		
	0,
	0x80, // ��Ҫ�޸ģ�Ĭ�� touchtype Ϊ 0x80 (������)������Ῠ�ڵ�����У׼��	  	 		
};					

uint8_t CMD_RDX=0XD0;
uint8_t CMD_RDY=0X90;

// �ṩһ���򵥵�΢����ʱ���������������������ʹ��
void delay_us(uint32_t us)
{
    uint32_t delay = (HAL_RCC_GetHCLKFreq() / 4000000 * us);
    while (delay--) { __NOP(); }
}

// ----------------------------------------------------------------------
// ����Ϊ���������룬Ϊ�˱���ԭ�ļ��ṹ����δ��ɾ������ʵ�������в������
// ----------------------------------------------------------------------
void TP_Write_Byte(uint8_t num)    
{  
	uint8_t count=0;   
	for(count=0;count<8;count++)  
	{ 	  
		if(num&0x80)TSDI=1;  
		else TSDI=0;   
		num<<=1;    
		TCLK=0; 
		delay_us(1);
		TCLK=1;		        
	}		 			    
} 		 
	   
uint16_t TP_Read_AD(uint8_t CMD)	  
{ 	 
	uint8_t count=0; 	  
	uint16_t Num=0; 
	TCLK=0;		 
	TSDI=0; 	
	TCS=0; 		
	TP_Write_Byte(CMD);
	delay_us(6);
	TCLK=0; 	     	    
	delay_us(1);    	   
	TCLK=1;		
	delay_us(1);    
	TCLK=0; 	     	    
	for(count=0;count<16;count++)
	{ 				  
		Num<<=1; 	 
		TCLK=0;	  	    	   
		delay_us(1);    
 		TCLK=1;
 		if(TSDO)Num++; 		 
	}  	
	Num>>=4;   	
	TCS=1;		 
	return(Num);   
}

#define READ_TIMES 5 	
#define LOST_VAL 1	  	
uint16_t TP_Read_XOY(uint8_t xy)
{
	uint16_t i, j;
	uint16_t buf[READ_TIMES];
	uint16_t sum=0;
	uint16_t temp;
	for(i=0;i<READ_TIMES;i++)buf[i]=TP_Read_AD(xy);		 		    
	for(i=0;i<READ_TIMES-1; i++)
	{
		for(j=i+1;j<READ_TIMES;j++)
		{
			if(buf[i]>buf[j])
			{
				temp=buf[i];
				buf[i]=buf[j];
				buf[j]=temp;
			}
		}
	}	  
	sum=0;
	for(i=LOST_VAL;i<READ_TIMES-LOST_VAL;i++)sum+=buf[i];
	temp=sum/(READ_TIMES-2*LOST_VAL);
	return temp;   
} 

uint8_t TP_Read_XY(uint16_t *x, uint16_t *y)
{
	uint16_t xtemp,ytemp;			 	 		  
	xtemp=TP_Read_XOY(CMD_RDX);
	ytemp=TP_Read_XOY(CMD_RDY);	  												   
	*x=xtemp;
	*y=ytemp;
	return 1;
}

#define ERR_RANGE 50  
uint8_t TP_Read_XY2(uint16_t *x, uint16_t *y) 
{
	uint16_t x1,y1;
 	uint16_t x2,y2;
 	uint8_t flag;    
    flag=TP_Read_XY(&x1,&y1);   
    if(flag==0)return(0);
    flag=TP_Read_XY(&x2,&y2);	   
    if(flag==0)return(0);   
    if(((x2<=x1&&x1<x2+ERR_RANGE)||(x1<=x2&&x2<x1+ERR_RANGE))
    &&((y2<=y1&&y1<y2+ERR_RANGE)||(y1<=y2&&y2<y1+ERR_RANGE)))
    {
        *x=(x1+x2)/2;
        *y=(y1+y2)/2;
        return 1;
    }else return 0;	  
}  
		  
// ----------------------------------------------------------------------
// �� LCD �йصĺ���
// ----------------------------------------------------------------------
void TP_Drow_Touch_Point(uint16_t x, uint16_t y, uint16_t color)
{
	POINT_COLOR=color;
	LCD_DrawLine(x-12,y,x+13,y);
	LCD_DrawLine(x,y-12,x,y+13);
	LCD_DrawPoint(x+1,y+1);
	LCD_DrawPoint(x-1,y+1);
	LCD_DrawPoint(x+1,y-1);
	LCD_DrawPoint(x-1,y-1);
	LCD_Draw_Circle(x,y,6);
}	  
		   
void TP_Draw_Big_Point(uint16_t x, uint16_t y, uint16_t color)
{	    
	POINT_COLOR=color;
	LCD_DrawPoint(x,y); 
	LCD_DrawPoint(x+1,y);
	LCD_DrawPoint(x,y+1);
	LCD_DrawPoint(x+1,y+1);	 	  	
}						  
		  
// ����ɨ��
uint8_t TP_Scan(uint8_t tp)
{			   
    // �ж�����ǵ�������ֱ�ӵ��� FT6336 ��ɨ�躯��
    if(tp_dev.touchtype & 0x80)
    {
        return FT6336_Scan(tp);
    }
    
    // ����Ϊ�������߼� (ʵ�ʲ���ִ��)
	if(TPEN==0)
	{
		if(tp)TP_Read_XY2(&tp_dev.x[0],&tp_dev.y[0]);
		else if(TP_Read_XY2(&tp_dev.x[0],&tp_dev.y[0]))
		{
	 		tp_dev.x[0]=tp_dev.xfac*tp_dev.x[0]+tp_dev.xoff;
			tp_dev.y[0]=tp_dev.yfac*tp_dev.y[0]+tp_dev.yoff;  
	 	} 
		if((tp_dev.sta&TP_PRES_DOWN)==0)
		{		 
			tp_dev.sta=TP_PRES_DOWN|TP_CATH_PRES;  
			tp_dev.x[4]=tp_dev.x[0];
			tp_dev.y[4]=tp_dev.y[0];  	   			 
		}			   
	}else
	{
		if(tp_dev.sta&TP_PRES_DOWN) tp_dev.sta&=~(1<<7);
		else
		{
			tp_dev.x[4]=0; tp_dev.y[4]=0;
			tp_dev.x[0]=0xffff; tp_dev.y[0]=0xffff;
		}	    
	}
	return tp_dev.sta&TP_PRES_DOWN;
}	  
	 
#define SAVE_ADDR_BASE 40
									    
//void TP_Save_Adjdata(void)
//{
//	uint8_t tempbuf[14];
//	int32_t temp;			 	   							  
//	temp=tp_dev.xfac*100000000;     
//	tempbuf[0]=temp; tempbuf[1]=temp>>8; tempbuf[2]=temp>>16; tempbuf[3]=temp>>24;
//	temp=tp_dev.yfac*100000000;    
//	tempbuf[4]=temp; tempbuf[5]=temp>>8; tempbuf[6]=temp>>16; tempbuf[7]=temp>>24;
//	tempbuf[8]=tp_dev.xoff; tempbuf[9]=tp_dev.xoff>>8;
//	tempbuf[10]=tp_dev.yoff; tempbuf[11]=tp_dev.yoff>>8;
//	tempbuf[12]=tp_dev.touchtype;
//	temp=0X0B;
//	tempbuf[13]=temp;
//	W25QX_Write_Page(tempbuf, SAVE_ADDR_BASE, 14); // ����������ֲ�� Flash ������
//}

//uint8_t TP_Get_Adjdata(void)
//{					  
//	int32_t tempfac;
//	uint8_t tempbufa[14];
//	if(W25QX_Flash_ReadID()==W25Q32 || W25QX_Flash_ReadID()==W25Q64) // �������64M Flash
//	{
//		W25QX_Read(tempbufa,SAVE_ADDR_BASE,14); // ����������ֲ�� Flash ������
//		tempfac=tempbufa[13];	
//		LCD_Clear(WHITE);
//		if(tempfac==0X0B)	
//		{    												 
//			tempfac=0;
//			tempfac|=tempbufa[3]; tempfac<<=8; tempfac|=tempbufa[2]; tempfac<<=8;
//			tempfac|=tempbufa[1]; tempfac<<=8; tempfac|=tempbufa[0];
//			tp_dev.xfac=(float)tempfac/100000000;
//			
//			tempfac=0;
//			tempfac|=tempbufa[7]; tempfac<<=8; tempfac|=tempbufa[6]; tempfac<<=8;
//			tempfac|=tempbufa[5]; tempfac<<=8; tempfac|=tempbufa[4];		
//			tp_dev.yfac=(float)tempfac/100000000;
//			
//			tp_dev.xoff=0; tp_dev.xoff|=tempbufa[9]; tp_dev.xoff<<=8; tp_dev.xoff|=tempbufa[8];
//			tp_dev.yoff=0; tp_dev.yoff|=tempbufa[11]; tp_dev.yoff<<=8; tp_dev.yoff|=tempbufa[10];		
//			
//			tp_dev.touchtype=tempbufa[12];	
//			if(tp_dev.touchtype) { CMD_RDX=0X90; CMD_RDY=0XD0; }
//			else                 { CMD_RDX=0XD0; CMD_RDY=0X90; }		 	
//			return 1;	 
//		}
//	}
//	return 0;
//}	 

uint8_t* const TP_REMIND_MSG_TBL=(uint8_t*)"Please use the stylus click the cross on the screen.";
 					  
void TP_Adj_Info_Show(uint16_t x0,uint16_t y0,uint16_t x1,uint16_t y1,uint16_t x2,uint16_t y2,uint16_t x3,uint16_t y3,uint16_t fac)
{	  
    // Ϊ�˲��������˺����ڵ��õ� LCD_ShowString �� LCD_ShowNum �����ھ��棬��ȷ�� lcd.h ���Ѷ���
	POINT_COLOR=RED;
	LCD_ShowString(40,160,lcddev.width,lcddev.height,16,(uint8_t*)"x1:");
	// ... (ʡ�Բ����ַ�����ʾ�����̳��ȣ���ԭ���߼�һ��)
 	LCD_ShowNum(40+56,240,fac,3,16); 	
}
		 
void TP_Adjust(void)
{								 
    // ��������ִ��У׼��ֱ�ӷ���
    if(tp_dev.touchtype & 0x80) return;
    
    // ... ԭ������У׼�߼�����������̫���Ҳ��ᱻִ�У�������������������� #if 0 ע�͵�������������ݣ�
}	 
	    
// ==========================================
// ���ģ���������ʼ��
// ==========================================
uint8_t TP_Init(void)
{
    
    // ע�⣺�޸���ԭ�� && 0x80 ���﷨���󣬸�Ϊ & 0x80
	if(tp_dev.touchtype & 0X80)	 	// ����ǵ�����
	{
		FT6336_Init();                  // ���� I2C ����оƬ��ʼ��
		tp_dev.scan = FT6336_Scan;		// ����ָ���
		return 0;
	}
//    else
//	{
//        // ��������ʼ���߼� (���Ӳ�������ߵ�����)
//		TP_Read_XY(&tp_dev.x[0],&tp_dev.y[0]);
//		W25QX_Init();
//		LCD_Clear(WHITE);
//		if(TP_Get_Adjdata()) return 0;
//		else
//		{ 										    			
//			TP_Adjust();  	
//			if(W25QX_Flash_ReadID()==W25Q32) TP_Save_Adjdata();
//		}			
//		TP_Get_Adjdata();	
//	}
//	return 1; 									 
}

