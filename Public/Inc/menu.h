/*
 * menu.h
 *
 *  Created on: Mar 20, 2025
 *      Author: lilang
 */

#ifndef INC_MENU_H_
#define INC_MENU_H_

#include "main.h"
#include "OLED.h"
#include <string.h>
#include "KEY.h"
#include "CTRL.h"
#include "EEPROM_M24C02.h"



#define MAX_ITEMS 3  // 每页最大显示项数


// 菜单项结构体
typedef struct MenuItem {
    char *name;                 				// 菜单显示名称
    struct MenuItem *parent;    				// 父菜单项
    struct MenuItem *child;     				// 子菜单项链表头
    struct MenuItem *next;      				// 同级下一个菜单项
    void (*display)(void);      				// 自定义显示函数
    void (*key_Mapping)(void); 	                // 按键事件映射函数

} MenuItem;

// 全局当前菜单指针
extern MenuItem *currentMenu;

// 函数声明
void Menu_DefaultDisplay(void);
void Menu_Refresh(void);
void Menu_KeyProcess(void);
void Menu_Init(void);


#endif /* INC_MENU_H_ */


