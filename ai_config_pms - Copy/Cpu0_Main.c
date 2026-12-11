#include "Ifx_Types.h"
#include "IfxCpu.h"
#include "IfxScuWdt.h"
#include "Ifx_Cfg_Ssw.h"

#include "IfxStm.h"

#include "SCU/Service/log.h"
#include "SCU/HAL/CAN/HalCan.h"
#include "SCU/Common/comm_can.h"
#include "SCU/HAL/HalStm.h"

IFX_ALIGN(4) IfxCpu_syncEvent cpuSyncEvent = 0;

static void app_canLoop(void)
{
        CanComm_Task();
        HalStm_DelayMs(1);

}



void core0_main(void)
{
    IfxCpu_enableInterrupts();
    
    IfxScuWdt_disableCpuWatchdog(IfxScuWdt_getCpuWatchdogPassword());
    IfxScuWdt_disableSafetyWatchdog(IfxScuWdt_getSafetyWatchdogPassword());
    
    IfxCpu_emitEvent(&cpuSyncEvent);
    IfxCpu_waitEvent(&cpuSyncEvent, 1);
    
    
    HalStm_Init();                  //STM初始化
    Log_Init(115200u);              //UART初始化
    if (CanComm_Init() != TRUE)     //CAN初始化
    {
        LOG_E("CAN", "init failed");
    }

    LOG_I("UART", "ready: 115200 8N1 (ASCLIN4, TX=P22.5, RX=P22.6)");


    while(1)
    {
        app_canLoop();
    }
}
