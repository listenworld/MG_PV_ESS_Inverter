//#include "IIC.h"
//#include "main.h"

//// 针对 G474 170MHz 优化的微秒级延时
//void CT_Delay(void)
//{
//    // 模拟约 2-5us 的延时，确保 I2C 通信频率在 100-400KHz
//    uint32_t i = 500; 
//    while(i--);
//}

//void CT_IIC_Init(void)
//{
//    CT_IIC_SCL(1);
//    CT_IIC_SDA(1);  
//}

//void CT_IIC_Start(void)
//{
//    CT_IIC_SDA(1);
//    CT_IIC_SCL(1);
//    CT_Delay();
//    CT_IIC_SDA(0); // START: 当SCL为高时，SDA由高变低
//    CT_Delay();
//    CT_IIC_SCL(0); // 钳住总线，准备发送数据
//}

//void CT_IIC_Stop(void)
//{
//    CT_IIC_SDA(0);
//    CT_IIC_SCL(1);
//    CT_Delay();
//    CT_IIC_SDA(1); // STOP: 当SCL为高时，SDA由低变高
//    CT_Delay();
//}

//uint8_t CT_IIC_Wait_Ack(void)
//{
//    uint8_t ucErrTime = 0;
//    CT_IIC_SDA(1); CT_Delay();
//    CT_IIC_SCL(1); CT_Delay();
//    while(CT_READ_SDA)
//    {
//        ucErrTime++;
//        if(ucErrTime > 250)
//        {
//            CT_IIC_Stop();
//            return 1;
//        }
//    }
//    CT_IIC_SCL(0);
//    return 0;  
//}

//void CT_IIC_Ack(void)
//{
//    CT_IIC_SCL(0);
//    CT_IIC_SDA(0);
//    CT_Delay();
//    CT_IIC_SCL(1);
//    CT_Delay();
//    CT_IIC_SCL(0);
//}

//// 不产生 ACK 应答
//void CT_IIC_NAck(void)
//{
//    CT_IIC_SCL(0);
//    CT_IIC_SDA(1);
//    CT_Delay();
//    CT_IIC_SCL(1);
//    CT_Delay();
//    CT_IIC_SCL(0);
//}

//void CT_IIC_Send_Byte(uint8_t txd)
//{                        
//    uint8_t t;   
//    for(t=0; t<8; t++)
//    {              
//        CT_IIC_SDA((txd & 0x80) >> 7);
//        txd <<= 1; 	  
//        CT_Delay();
//        CT_IIC_SCL(1);
//        CT_Delay(); 
//        CT_IIC_SCL(0);	
//        CT_Delay();
//    }	 
//} 	    

//uint8_t CT_IIC_Read_Byte(uint8_t ack)
//{
//    uint8_t i, receive = 0;
//    for(i=0; i<8; i++ )
//    {
//        CT_IIC_SCL(0); 
//        CT_Delay();
//        CT_IIC_SCL(1);
//        receive <<= 1;
//        if(CT_READ_SDA) receive++;   
//        CT_Delay(); 
//    }					 
//    if (!ack) CT_IIC_NAck();
//    else CT_IIC_Ack(); 
//    return receive;
//}
