/*
 * menu.c
 *
 *  Created on: Mar 20, 2025
 *      Author: lilang
 */

/**
  * @file    menu.c
  * @brief   OLED多级菜单系统使用说明
  * @version V1.2
  * @date    2026-04-20
  *
  * @note    功能特性：
  *          - 支持无限级菜单嵌套
  *          - 提供默认显示模板和按键处理逻辑
  *          - 支持单次/连续两种刷新模式
  *          - 自动处理菜单项高亮和导航
  *          - 最大支持4项/页的显示（通过MAX_ITEMS配置）
  *
  * @section 使用步骤
  * 1. 硬件准备
  *    - 确认OLED模块正确连接
  *    - 配置KEY_UP/KEY_DOWN/KEY_ENTER/KEY_BACK按键GPIO
  * 
  * 2. 系统集成
  *    - 将menu.h/menu.c加入工程
  *    - 在main.h中包含所需头文件
  *    - 调用Menu_Init()初始化菜单结构
  * 
  * 3. 菜单项定义（参考示例）
  *    - 在menu.c中定义新的MenuItem结构体
  *    - 配置name/display/key_handler/refresh_mode等参数
  *    - 修改Menu_Init()中的链表关系
  * 
  * 4. 主循环处理
  *    - 周期调用Menu_KeyProcess(Key_Scan())
  *    - 调用Menu_Refresh()执行显示刷新
  *
  * @section API说明
  * | 函数名称               | 功能说明                         | 调用时机                |
  * |------------------------|---------------------------------|-------------------------|
  * | Menu_Init()            | 初始化菜单层级结构               | 系统启动时调用一次       |
  * | Menu_KeyProcess()      | 处理按键输入                     | 检测到按键事件后立即调用 |
  * | Menu_Refresh()         | 执行显示刷新                     | 主循环中持续调用         |
  * | Menu_DefaultDisplay()  | 默认菜单显示模板                 | 菜单项display=NULL时调用|
  *
  * @section 自定义显示函数
  * 1. 在menu.c中定义显示函数：
  * void CustomDisplay(void) {
  *     OLED_Clear();
  *     OLED_Chinese(0,0,"自定义菜单");
  *     // 添加显示内容
  *     OLED_Update();
  * }
	*/
/***********************************
	本驱动文件仅适配HAL库版本
***********************************/
#include "menu.h"
#include "CTRL.h"
#include "OLED.h"
#include <stdint.h>


MenuItem *currentMenu = NULL;        // 全局当前菜单指针

// 菜单显示相关变量
static uint8_t current_offset = 0;      // 当前页起始下标（0-based）
static uint8_t selectedIndex = 1;      // 当前选中项（1-based，整体子项序号）

float FPS = 60;

/*--------------外部调用区--------------*/


/*-----------------end-----------------*/


/**
  * @brief  用户编写菜单需要编写三个部分，一.菜单内容显示函数，二.系统菜单定义
	* 三.添加进入菜单初始化的链表中
	* @note  
  */



/* 菜单内容显示函数 ---用户可自定义部分*/
//属于show函数


/******************************菜单显示函数*************************************///

/**
  * @brief  默认菜单显示函数
  * @note   显示当前菜单层级，包含以下元素：
  *         - 顶部状态栏显示当前菜单名称（右对齐）
  *         - 列表式显示子菜单项（每项占16像素高度）
  *         - 高亮显示选中项（反色矩形框）
  * @note   标题显示规则：
  *         - 存在父菜单时显示当前菜单名称（右对齐）
  *         - 根菜单显示"main"标识
  */
void Menu_DefaultDisplay(void) 
{
    OLED_Clear();

    // 显示菜单标题
    OLED_string(0, 0, "================");
    OLED_string(64 - strlen(currentMenu->name)*4, 0, currentMenu->name);
    if(  state_machine.flag_t.start_flag == 0)
    {
        OLED_string(88, 16, "[OFF]");
    }
    else 
    {
        OLED_string(88, 16, "[ON]");
    }

    // 显示菜单项
    MenuItem *item = currentMenu->child;
    for(uint8_t i = 0;i < current_offset && item; i++)
    {
      item = item->next;
    }


    for(uint8_t i = 1; i <= MAX_ITEMS && item; i++) 
	{
        // 高亮显示选中项
        OLED_string(0, i*16, item->name);
        if((i + current_offset) == selectedIndex) 
        {
            OLED_ReverseArea(0, i*16, strlen(item->name)*8, 16);
        }
        item = item->next;
    }    
    
    OLED_Update();  
}

// 定义参数结构体
typedef struct {
    char *name;
    float *ref;
    float *value;
    char *unit;
    float max;
    float min;
    uint8_t Addr;
} ParamItem;



ParamItem params[] = 
{
    {"Vrms:", &Ref.Urms,&rms_U.RMS_Value,"V",30,1,EEPROM_ADDR_VOLTAGE},
    {"Irms:", &Ref.Irms,&rms_I.RMS_Value,"A",5,1,EEPROM_ADDR_CURRENT},
    {"Udc:", NULL, &sensor_data.Udc,"V",0,0,0xFF},
    {"Idc:", NULL, &sensor_data.Idc,"A",0,0,0xFF},
    {"Hz:", &Ref.Hz, &Ref.Hz,"Hz",100,10,EEPROM_ADDR_FREQ},
    {"Temp:", &Ref.Temp, &sensor_data.TEMP,"C",120,10,EEPROM_ADDR_TEMP},
    {"Po:", NULL, &sensor_data.Po,"W",0,0,0xFF},
    {"Pin:", NULL, &sensor_data.Pin,"W",0,0,0xFF},
    {"Eta:", NULL, &sensor_data.eta,"%",0,0,0xFF},

};

#define PARAM_COUNT 9

uint8_t flag_setting = 0;

void Params_Display(void) 
{
    OLED_Clear();
    // 显示标题
    OLED_string(0, 0, "================");
    OLED_string(64 - strlen(currentMenu->name)*4, 0, currentMenu->name);

    for(uint8_t i = 1; i <= MAX_ITEMS && (current_offset + i) <= PARAM_COUNT; i++) 
	{
        uint8_t temp_index = current_offset + i;
        OLED_string(0,i*16,params[temp_index-1].name);
        OLED_FNum2(42, i*16, *params[temp_index-1].value);
        OLED_string(96, i*16, params[temp_index-1].unit);
        if(temp_index == selectedIndex) 
        {
            if(flag_setting == 1)
            {
                OLED_FNum2(42, i*16, *params[temp_index-1].ref);  
                char Data[10]= {0};
                sprintf(Data, "%.2f" , *params[temp_index-1].ref);
                OLED_ReverseArea(42, i*16, strlen(Data)*8, 16);

            }
            OLED_string(112,i*16,"<-");
        }
    } 

    OLED_Update();  
}

void Mode_Display(void) 
{
    OLED_Clear();
    OLED_string(0, 0, "================");
    OLED_string(64 - strlen(currentMenu->name)*4, 0, currentMenu->name);

    OLED_string(0, 20, "V_MODE:");
    OLED_string(0, 36, "I_MODE:");
    if(state_machine.run_mode == MODE_V_SOURCE)
    {
        OLED_string(80, 20, "[ON]");
        OLED_string(80, 36, "[OFF]");
        OLED_ReverseArea(80, 20,  32, 16);

    }
    else if(state_machine.run_mode == MODE_I_SOURCE)
    {
        OLED_string(80, 20, "[OFF]");
        OLED_string(80, 36, "[ON]");
        OLED_ReverseArea(80, 36,  32, 16);
    }
    
    OLED_Update();  
}

void Setting_DefaultDisplay(void) 
{
    OLED_Clear();
    
    OLED_string(0, 0, "================");
    OLED_string(64 - strlen(currentMenu->name)*4, 0, currentMenu->name);	
    
    
    OLED_Update();  
}

void Fault_Display(void) 
{
    OLED_Clear();
    
    OLED_string(0, 0, "================");
    OLED_string(64 - strlen(currentMenu->name)*4, 0, currentMenu->name);	

    OLED_string(0, 16, "OVP:<->");
    OLED_string(0, 32, "UVP:<->");
    OLED_string(0, 48, "OTP:<->");
    OLED_string(64, 16, "OCP:<->");
    OLED_string(64, 32, "SCP:<->");

    if(state_machine.flag_t.fault_flag == OVP)OLED_string(40, 16, "!");
    else if(state_machine.flag_t.fault_flag == UVP)OLED_string(40, 32, "!");
    else if(state_machine.flag_t.fault_flag == OTP)OLED_string(40, 48, "!");
    else if(state_machine.flag_t.fault_flag == OCP)OLED_string(104, 16, "!");
    else if(state_machine.flag_t.fault_flag == SCP)OLED_string(104, 32, "!");

    OLED_Update();  
}

void THD_Display(void) 
{
    OLED_Clear();
    OLED_string(0, 0, "================");
    OLED_string(64 - strlen(currentMenu->name)*4, 0, currentMenu->name);	    
    OLED_string(0, 16, "THD:     %");   OLED_FNum2(40, 16, THD_ha.result.THD);
    OLED_string(0, 32, "fo:      Hz");  OLED_FNum2(32, 32, Ref.Hz);



    OLED_Update(); 
}

/******************************************************************************///
/******************************各类按键函数*************************************///
/******************************************************************************///

/*-------------------------------菜单按键--------------------------------------*///
void MENU_EVENT_Switch(KeyID id)//电源开关
{
    state_machine.flag_t.start_flag ^= 1;
	state_machine.current_state = STATE_FAULT;

}

void MENU_EVENT_ENTER(KeyID id)//进入下一级菜单
{
  uint8_t item_count = 0;
  MenuItem *item = currentMenu->child;
  
  if(item == NULL)return;

  // 统计子菜单数量并找到选中的菜单项
  while(item) 
  {
    item_count++;
    if(item_count == selectedIndex) 
    {
        break;
    }
    item = item->next;
  }
  
  currentMenu = item;
  selectedIndex = 1;            // 重置选中索引
  current_offset = 0;           // 重置滚动偏移

  currentMenu->key_Mapping();   //执行按键事件映射
}

void MENU_EVENT_BACK(KeyID id)//返回上一级菜单
{
  if(currentMenu->parent != NULL) 
  {
    currentMenu = currentMenu->parent;
    selectedIndex = 1;          // 重置选中索引
    current_offset = 0;         // 重置滚动偏移
  }

  currentMenu->key_Mapping();   //执行按键事件映射
}

void MENU_EVENT_UP(KeyID id)//菜单导航键:向上
{
    uint8_t item_count = 0;
    MenuItem *item = currentMenu->child;
    
    // 统计子菜单总数
    while(item) 
    {
        item_count++;
        item = item->next;
    }
    
    if(item_count == 0)
    {

        return;
    }
    
    // 向上移动选中项
    if(selectedIndex > 1) 
    {
        selectedIndex--;
    } else 
    {
        // 可选：循环到最后一个
        selectedIndex = item_count;
        current_offset = selectedIndex - MAX_ITEMS;

    }
    
    // 检查是否需要滚动
    if(selectedIndex < current_offset + 1) 
    {
        current_offset = selectedIndex - 1;
        if(current_offset < 0) current_offset = 0;
    }
}

void MENU_EVENT_DOWN(KeyID id)//菜单导航键:向下
{
    uint8_t item_count = 0;
    MenuItem *item = currentMenu->child;
    
    // 统计子菜单总数
    while(item) 
    {
        item_count++;
        item = item->next;
    }
    
    if(item_count == 0) 
    {

        return;
    }    

    // 向下移动选中项
    if(selectedIndex < item_count) 
    {
        selectedIndex++;
    } else 
    {
        // 可选：循环到第一个
        selectedIndex = 1;
        current_offset = 0;
    }
    
    // 检查是否需要滚动
    if(selectedIndex > current_offset + MAX_ITEMS) 
    {
        current_offset = selectedIndex - MAX_ITEMS;
    }
  
}

/*-------------------------------参数按键--------------------------------------*///

void Params_EVENT_Setting_ENTER(KeyID id)//参数界面设置进入键
{
    if(params[selectedIndex-1].ref != NULL)//进入参数设置模式
    {
        flag_setting = 1;
    }
}

void Params_EVENT_Setting_BACK(KeyID id)//参数界面设置退出键
{
    flag_setting = 0;
    M24C02_Write_Page(params[selectedIndex-1].Addr,(uint8_t*)params[selectedIndex-1].ref,4);
    uint16_t temp_cycle = (uint16_t)(20000 / Ref.Hz);
    mid_IL.Cycle_Count = temp_cycle;
    mid_UO.Cycle_Count = temp_cycle;
    rms_U.Cycle_Count = temp_cycle;
    rms_I.Cycle_Count = temp_cycle;
    rms_U.Cycle_f =  Ref.Hz / 20000.0f;
    rms_I.Cycle_f =  Ref.Hz / 20000.0f;
    Harmonic_Analyzer_Init(&THD_ha,Ref.Hz,20000,50,FFT_WINDOW_HANNING);
   

}

void Params_EVENT_Setting_UP(KeyID id)//参考值上调键
{
    if(flag_setting == 1)//如果处于参数设置模式
    {
        uint8_t temp_index = selectedIndex-1;
        *params[temp_index].ref += 1.0f;
        if(*params[temp_index].ref > params[temp_index].max)
        {
            *params[temp_index].ref = params[temp_index].max;
        }
    }
}

void Params_EVENT_Setting_DOWN(KeyID id)//参考值下调键
{
    if(flag_setting == 1)//如果处于参数设置模式
    {
        uint8_t temp_index = selectedIndex-1;
        *params[temp_index].ref -= 1.0f;
        if(*params[temp_index].ref < params[temp_index].min)
        {
            *params[temp_index].ref = params[temp_index].min;
        }
    }
}

void Params_EVENT_UP(KeyID id)//参数界面导航键:向上
{
    uint8_t item_count = PARAM_COUNT;
    
    if(item_count == 0 || flag_setting == 1)
    {

        return;
    }
    
    // 向上移动选中项
    if(selectedIndex > 1) 
    {
        selectedIndex--;
    } else 
    {
        // 可选：循环到最后一个
        selectedIndex = item_count;
        current_offset = selectedIndex - MAX_ITEMS;
    }
    
    // 检查是否需要滚动
    if(selectedIndex < current_offset + 1) 
    {
        current_offset = selectedIndex - 1;
        if(current_offset < 0) current_offset = 0;
    }
}

void Params_EVENT_DOWN(KeyID id)//参数界面导航键:向下
{
    uint8_t item_count = PARAM_COUNT;
    
    
    if(item_count == 0 || flag_setting == 1)
    {

        return;
    }    

    // 向下移动选中项
    if(selectedIndex < item_count) 
    {
        selectedIndex++;
    } else 
    {
        // 可选：循环到第一个
        selectedIndex = 1;
        current_offset = 0;
    }
    
    // 检查是否需要滚动
    if(selectedIndex > current_offset + MAX_ITEMS) 
    {
        current_offset = selectedIndex - MAX_ITEMS;
    }
  
}
/*-------------------------------模式按键--------------------------------------*///

void Mode_EVENT_Switch(KeyID id)//模式切换键
{
    if(state_machine.run_mode == MODE_V_SOURCE)state_machine.run_mode = MODE_I_SOURCE; //设置电压源运行模式
    else if(state_machine.run_mode == MODE_I_SOURCE)state_machine.run_mode = MODE_V_SOURCE; //设置电流源运行模式

	state_machine.current_state = STATE_Init;

}
/*-------------------------------故障按键--------------------------------------*///
void Fault_EVENT_Reset(KeyID id)//复位键
{
    state_machine.flag_t.fault_flag = 0;

}




/******************************************************************************///
/******************************按键映射函数*************************************///
/******************************************************************************///

void main_mapping(void)
{
  key_handles[0].action_cb[KEY_ACT_DOWN] = NULL;
  key_handles[0].action_cb[KEY_ACT_UP] = NULL;
  key_handles[0].action_cb[KEY_ACT_CLICK] = MENU_EVENT_ENTER;
  key_handles[0].action_cb[KEY_ACT_LONG_PRESS_START] = MENU_EVENT_Switch;
  key_handles[0].action_cb[KEY_ACT_DOUBLE_CLICK] = NULL;
  key_handles[0].action_cb[KEY_ACT_LONG_PRESS_HOLD] = NULL;

  key_handles[1].action_cb[KEY_ACT_DOWN] = NULL;
  key_handles[1].action_cb[KEY_ACT_UP] = NULL;
  key_handles[1].action_cb[KEY_ACT_CLICK] = MENU_EVENT_BACK;
  key_handles[1].action_cb[KEY_ACT_LONG_PRESS_START] = NULL;
  key_handles[1].action_cb[KEY_ACT_DOUBLE_CLICK] = NULL;
  key_handles[1].action_cb[KEY_ACT_LONG_PRESS_HOLD] = NULL;

  key_handles[2].action_cb[KEY_ACT_DOWN] = MENU_EVENT_DOWN;
  key_handles[2].action_cb[KEY_ACT_UP] = NULL;
  key_handles[2].action_cb[KEY_ACT_CLICK] = NULL;
  key_handles[2].action_cb[KEY_ACT_LONG_PRESS_START] = NULL;
  key_handles[2].action_cb[KEY_ACT_DOUBLE_CLICK] = NULL;
  key_handles[2].action_cb[KEY_ACT_LONG_PRESS_HOLD] = MENU_EVENT_DOWN;

  key_handles[3].action_cb[KEY_ACT_DOWN] = MENU_EVENT_UP;
  key_handles[3].action_cb[KEY_ACT_UP] = NULL;
  key_handles[3].action_cb[KEY_ACT_CLICK] = NULL;
  key_handles[3].action_cb[KEY_ACT_LONG_PRESS_START] = NULL;
  key_handles[3].action_cb[KEY_ACT_DOUBLE_CLICK] = NULL;
  key_handles[3].action_cb[KEY_ACT_LONG_PRESS_HOLD] = MENU_EVENT_UP;

}

void params_mapping(void)
{
  key_handles[0].action_cb[KEY_ACT_DOWN] = NULL;
  key_handles[0].action_cb[KEY_ACT_UP] = NULL;
  key_handles[0].action_cb[KEY_ACT_CLICK] = NULL;
  key_handles[0].action_cb[KEY_ACT_LONG_PRESS_START] = NULL;
  key_handles[0].action_cb[KEY_ACT_DOUBLE_CLICK] = Params_EVENT_Setting_ENTER;
  key_handles[0].action_cb[KEY_ACT_LONG_PRESS_HOLD] = NULL;

  key_handles[1].action_cb[KEY_ACT_DOWN] = NULL;
  key_handles[1].action_cb[KEY_ACT_UP] = NULL;
  key_handles[1].action_cb[KEY_ACT_CLICK] = MENU_EVENT_BACK;
  key_handles[1].action_cb[KEY_ACT_LONG_PRESS_START] = NULL;
  key_handles[1].action_cb[KEY_ACT_DOUBLE_CLICK] = Params_EVENT_Setting_BACK;
  key_handles[1].action_cb[KEY_ACT_LONG_PRESS_HOLD] = NULL;

  key_handles[2].action_cb[KEY_ACT_DOWN] = Params_EVENT_DOWN;
  key_handles[2].action_cb[KEY_ACT_UP] = NULL;
  key_handles[2].action_cb[KEY_ACT_CLICK] = Params_EVENT_Setting_DOWN;
  key_handles[2].action_cb[KEY_ACT_LONG_PRESS_START] = NULL;
  key_handles[2].action_cb[KEY_ACT_DOUBLE_CLICK] = NULL;
  key_handles[2].action_cb[KEY_ACT_LONG_PRESS_HOLD] = Params_EVENT_Setting_DOWN;

  key_handles[3].action_cb[KEY_ACT_DOWN] = Params_EVENT_UP;
  key_handles[3].action_cb[KEY_ACT_UP] = NULL;
  key_handles[3].action_cb[KEY_ACT_CLICK] = Params_EVENT_Setting_UP;
  key_handles[3].action_cb[KEY_ACT_LONG_PRESS_START] = NULL;
  key_handles[3].action_cb[KEY_ACT_DOUBLE_CLICK] = NULL;
  key_handles[3].action_cb[KEY_ACT_LONG_PRESS_HOLD] = Params_EVENT_Setting_UP;

}

void mode_mapping(void)
{
  key_handles[0].action_cb[KEY_ACT_DOWN] = NULL;
  key_handles[0].action_cb[KEY_ACT_UP] = NULL;
  key_handles[0].action_cb[KEY_ACT_CLICK] = NULL;
  key_handles[0].action_cb[KEY_ACT_LONG_PRESS_START] = Mode_EVENT_Switch;
  key_handles[0].action_cb[KEY_ACT_DOUBLE_CLICK] = NULL;
  key_handles[0].action_cb[KEY_ACT_LONG_PRESS_HOLD] = NULL;

  key_handles[1].action_cb[KEY_ACT_DOWN] = NULL;
  key_handles[1].action_cb[KEY_ACT_UP] = NULL;
  key_handles[1].action_cb[KEY_ACT_CLICK] = MENU_EVENT_BACK;
  key_handles[1].action_cb[KEY_ACT_LONG_PRESS_START] = NULL;
  key_handles[1].action_cb[KEY_ACT_DOUBLE_CLICK] = NULL;
  key_handles[1].action_cb[KEY_ACT_LONG_PRESS_HOLD] = NULL;

  key_handles[2].action_cb[KEY_ACT_DOWN] = NULL;
  key_handles[2].action_cb[KEY_ACT_UP] = NULL;
  key_handles[2].action_cb[KEY_ACT_CLICK] = NULL;
  key_handles[2].action_cb[KEY_ACT_LONG_PRESS_START] = NULL;
  key_handles[2].action_cb[KEY_ACT_DOUBLE_CLICK] = NULL;
  key_handles[2].action_cb[KEY_ACT_LONG_PRESS_HOLD] = NULL;

  key_handles[3].action_cb[KEY_ACT_DOWN] = NULL;
  key_handles[3].action_cb[KEY_ACT_UP] = NULL;
  key_handles[3].action_cb[KEY_ACT_CLICK] = NULL;
  key_handles[3].action_cb[KEY_ACT_LONG_PRESS_START] = NULL;
  key_handles[3].action_cb[KEY_ACT_DOUBLE_CLICK] = NULL;
  key_handles[3].action_cb[KEY_ACT_LONG_PRESS_HOLD] = NULL;

}

void fault_mapping(void)
{
  key_handles[0].action_cb[KEY_ACT_DOWN] = NULL;
  key_handles[0].action_cb[KEY_ACT_UP] = NULL;
  key_handles[0].action_cb[KEY_ACT_CLICK] = NULL;
  key_handles[0].action_cb[KEY_ACT_LONG_PRESS_START] = NULL;
  key_handles[0].action_cb[KEY_ACT_DOUBLE_CLICK] = NULL;
  key_handles[0].action_cb[KEY_ACT_LONG_PRESS_HOLD] = NULL;

  key_handles[1].action_cb[KEY_ACT_DOWN] = NULL;
  key_handles[1].action_cb[KEY_ACT_UP] = NULL;
  key_handles[1].action_cb[KEY_ACT_CLICK] = MENU_EVENT_BACK;
  key_handles[1].action_cb[KEY_ACT_LONG_PRESS_START] = NULL;
  key_handles[1].action_cb[KEY_ACT_DOUBLE_CLICK] = NULL;
  key_handles[1].action_cb[KEY_ACT_LONG_PRESS_HOLD] = NULL;

  key_handles[2].action_cb[KEY_ACT_DOWN] = NULL;
  key_handles[2].action_cb[KEY_ACT_UP] = NULL;
  key_handles[2].action_cb[KEY_ACT_CLICK] = NULL;
  key_handles[2].action_cb[KEY_ACT_LONG_PRESS_START] = NULL;
  key_handles[2].action_cb[KEY_ACT_DOUBLE_CLICK] = NULL;
  key_handles[2].action_cb[KEY_ACT_LONG_PRESS_HOLD] = NULL;

  key_handles[3].action_cb[KEY_ACT_DOWN] = NULL;
  key_handles[3].action_cb[KEY_ACT_UP] = NULL;
  key_handles[3].action_cb[KEY_ACT_CLICK] = NULL;
  key_handles[3].action_cb[KEY_ACT_LONG_PRESS_START] = Fault_EVENT_Reset;
  key_handles[3].action_cb[KEY_ACT_DOUBLE_CLICK] = NULL;
  key_handles[3].action_cb[KEY_ACT_LONG_PRESS_HOLD] = NULL;

}

void thd_mapping(void)
{
  key_handles[0].action_cb[KEY_ACT_DOWN] = NULL;
  key_handles[0].action_cb[KEY_ACT_UP] = NULL;
  key_handles[0].action_cb[KEY_ACT_CLICK] = NULL;
  key_handles[0].action_cb[KEY_ACT_LONG_PRESS_START] = NULL;
  key_handles[0].action_cb[KEY_ACT_DOUBLE_CLICK] = NULL;
  key_handles[0].action_cb[KEY_ACT_LONG_PRESS_HOLD] = NULL;

  key_handles[1].action_cb[KEY_ACT_DOWN] = NULL;
  key_handles[1].action_cb[KEY_ACT_UP] = NULL;
  key_handles[1].action_cb[KEY_ACT_CLICK] = MENU_EVENT_BACK;
  key_handles[1].action_cb[KEY_ACT_LONG_PRESS_START] = NULL;
  key_handles[1].action_cb[KEY_ACT_DOUBLE_CLICK] = NULL;
  key_handles[1].action_cb[KEY_ACT_LONG_PRESS_HOLD] = NULL;

  key_handles[2].action_cb[KEY_ACT_DOWN] = NULL;
  key_handles[2].action_cb[KEY_ACT_UP] = NULL;
  key_handles[2].action_cb[KEY_ACT_CLICK] = NULL;
  key_handles[2].action_cb[KEY_ACT_LONG_PRESS_START] = NULL;
  key_handles[2].action_cb[KEY_ACT_DOUBLE_CLICK] = NULL;
  key_handles[2].action_cb[KEY_ACT_LONG_PRESS_HOLD] = NULL;

  key_handles[3].action_cb[KEY_ACT_DOWN] = NULL;
  key_handles[3].action_cb[KEY_ACT_UP] = NULL;
  key_handles[3].action_cb[KEY_ACT_CLICK] = NULL;
  key_handles[3].action_cb[KEY_ACT_LONG_PRESS_START] = NULL;
  key_handles[3].action_cb[KEY_ACT_DOUBLE_CLICK] = NULL;
  key_handles[3].action_cb[KEY_ACT_LONG_PRESS_HOLD] = NULL;

}

/******************************系统菜单定义*************************************///end

/* 系统菜单定义 */
MenuItem menuMain = {
    .name = "Main",
    .display = Menu_DefaultDisplay,
    .key_Mapping = main_mapping
};

MenuItem menuParams = {
    .name = "Params",
    .display = Params_Display,
    .key_Mapping = params_mapping
};


MenuItem menuMode = {
    .name = "Mode",
    .display = Mode_Display,
    .key_Mapping = mode_mapping
};

MenuItem menuSetting = {
    .name = "setting",
    .display = Setting_DefaultDisplay,
    .key_Mapping = main_mapping
};

MenuItem menuFault = {
    .name = "Fault",
    .display = Fault_Display,
    .key_Mapping = fault_mapping
};

MenuItem menuTHD = {
    .name = "THD",
    .display = THD_Display,
    .key_Mapping = thd_mapping
};

/**
  * @brief  菜单系统初始化
  * @note   构建菜单层级结构，设置父子关系和同级关系
  *         初始化当前菜单指针和选中项索引
  *         示例结构：
  *         Main
  *         ├─ Set
  *         ├─ Mode
  *         └─ Show
  *             └─ DateTime
  */
void Menu_Init(void) 
{
    // 构建菜单结构
	//Params
    menuMain.child = &menuParams;
    menuParams.parent = &menuMain;
	//Mode
	menuParams.next = &menuMode;
    menuMode.parent = &menuMain;
	//Setting
    menuMode.next = &menuSetting;
    menuSetting.parent = &menuMain;
    //Fault
    menuSetting.next = &menuFault;
    menuFault.parent = &menuMain;

    menuFault.next = &menuTHD;
    menuTHD.parent = &menuMain;

    main_mapping();	
    // 初始化显示
    currentMenu = &menuMain;
    selectedIndex = 1;
}

/******************************菜单刷新与按键检测*************************************///

void Menu_Refresh(void) 
{
	currentMenu->display();
}



void Menu_KeyProcess(void) 
{
  // 扫描所有按键；按键事件通过注册的回调映射到 MENU_EVENT_*
  Key_ALL_Scan();

}

