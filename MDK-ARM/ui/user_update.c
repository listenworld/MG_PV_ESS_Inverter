#include "user_update.h"

#define BUF_SIZE 160  //缓冲区存储400个数据

uint8_t _index = 0;
static lv_obj_t * screen;
static lv_obj_t * scr_chart;
static lv_obj_t * fft_background;

static lv_obj_t * chart;
static lv_obj_t * chart_fft;
static lv_chart_series_t * series1;
static lv_chart_series_t * series2;
static lv_timer_t * timer1;
static lv_timer_t * timer2;

static lv_obj_t * label_THD_value;
static lv_obj_t * chinese_channal;
static lv_obj_t * chinese_Fan;
static lv_obj_t * chinese_PV;
static lv_obj_t * chinese_INV;
static lv_obj_t * label_Sys_state;
static lv_obj_t * label_Fan_state;
static lv_obj_t * label_PV_state;
static lv_obj_t * label_INV_state;
static lv_obj_t * label_liwang;
static lv_obj_t * label_auto;
static lv_obj_t * label_output;
static lv_obj_t * label_p_val;
static lv_obj_t * label_set_val;
static lv_obj_t * dropdown_v_A;

static lv_obj_t * label_temp_val;
static lv_obj_t * label_SOC_val;
static lv_obj_t * label_current_Wh_val;
static lv_obj_t * label_BUS_V_val;
static lv_obj_t * label_UO_val;
static lv_obj_t * label_BAT_V_val;
static lv_obj_t * label_PV_V_val;
static lv_obj_t * label_RMS_IL_val;
static lv_obj_t * label_BAT_I_val;
static lv_obj_t * label_PV_I_val;
static lv_obj_t * label_grid_p_val;
static lv_obj_t * label_PV_p_val;



static lv_obj_t * data;

static lv_obj_t * btn_auto;
static lv_obj_t * btn_output;
static lv_obj_t * btn_add;
static lv_obj_t * btn_reduce;
static lv_obj_t * btn_set;
static lv_obj_t * btn_Fan;
static lv_obj_t * btn_PV;
static lv_obj_t * btn_INV;

static float current_scale_y_v = 1.0f;
static float current_scale_y_A = 2.0f;
static float current_scale_x = 1.0f;
static float current_scale_zoom = 1.0f;
static uint16_t power_val = 50;
static int32_t temp[BUF_SIZE];
static bool Sys_state = false; // 全局记录并网状态 方便按钮切换 false=OFF, true=ON
static bool Fan_state = false; // 全局记录风扇状态 方便按钮切换 false=OFF, true=ON
static bool PV_state = false; // 全局记录光伏状态 方便按钮切换 false=OFF, true=ON
static bool liwang_state = false; // 全局记录离网状态 方便按钮切换 false=OFF, true=ON
static bool auto_state = false; // 全局记录自动状态 方便按钮切换 false=OFF, true=ON
static bool output_state = false; // 全局记录输出状态 方便按钮切换 false=OFF, true=ON
static bool INV_state = false; // 全局记录INV状态 方便按钮切换 false=OFF, true=ON
static uint32_t current_point_count = BUF_SIZE; //当前x轴显示点数

// ========== 环形缓冲区 ==========

static int32_t ring_buf[BUF_SIZE];
static uint32_t buf_head = 0; //下一个数据写入的位置
static uint32_t total_samples = 0; //总共采集的点数（持续累加）

void switch_data_source(uint8_t index);

//获取ADC采样数据
void get_ADC_data(uint8_t index)
{
    switch(index){
        case 0 :
       buf_push2((int32_t)AD1_Buf[ADC1_BUS_V]);
        break;

        case 1 :
        buf_push2((int32_t)(int16_t)AD1_Buf[ADC1_UO]);
        break;

        case 2 :
        buf_push2((int32_t)AD2_Buf[ADC2_BAT_V]);
        break;

        case 3 :
        buf_push2((int32_t)AD3_Buf[ADC3_PV_V]);
        break;

        case 4 :
        buf_push2((int32_t)(int16_t)AD1_Buf[ADC1_IL]);
        break;

        case 5 :
        buf_push2((int32_t)(int16_t)AD2_Buf[ADC2_BAT_I]);
        break;

        case 6 :
        buf_push2((int32_t)AD3_Buf[ADC3_PV_I]);  
        break;

    default:
        break;
    }
}

//模拟ADC采样到屏幕显示数据 并存储进缓冲区
void buf_push2(int32_t value)
{
    ring_buf[buf_head] = value;
    buf_head = (buf_head + 1) % BUF_SIZE;
    total_samples ++;
}

//从缓冲区中提取最新的count个点 存到dst数组当中
void buf_get_latest2(int32_t *dst,uint32_t count)
{
    //如果历史数据还不够，那就补0
    if(total_samples < count)
    {
        uint32_t pad = count - total_samples;
        memset(dst,0,pad * sizeof(int32_t));//你要清零 pad 个 int32_t，就必须告诉它这 pad 个东西一共占多少字节，它才能清对。
        //然后把所有其他数据拷贝到补0之后
        for(uint32_t i = 0;i < total_samples ; i++)
        {
            dst[pad + i] = ring_buf[i % BUF_SIZE];
        }
    }
    else
    {
        //如果历史数据足够，提取最新count个数据
        uint32_t start_idx = (buf_head - count + BUF_SIZE) % BUF_SIZE;
        for(uint32_t i = 0 ; i < count ; i++)
        {
            dst[i] = ring_buf[(start_idx + i) % BUF_SIZE];
        }
    }
}

static void chart_refresh_from_buffer2(void)
{
    buf_get_latest2(temp, current_point_count);

		lv_chart_set_series_ext_y_array(chart,series1,temp);

		lv_chart_refresh(chart);
}

// x轴存储数据点改变事件
static void zoom_chart_x_time(float scale_factor_x)
{
    uint32_t new_count = (uint32_t)(BUF_SIZE * scale_factor_x);
    if(new_count < 10)new_count = 10;      // 最少10个点
    if(new_count > BUF_SIZE) new_count = BUF_SIZE;  // 最多不超过缓冲区

    current_point_count = new_count;
    lv_chart_set_point_count(chart, new_count);
    chart_refresh_from_buffer2();  // 立即回填历史数据
}
// y轴（电压模式）存储数据点改变事件
static void zoom_chart_y_v(float scale_factor_y_v)
{
    lv_chart_set_axis_range(chart,LV_CHART_AXIS_PRIMARY_Y, -4096 * scale_factor_y_v, 4096 * scale_factor_y_v);
}
// y轴（电流模式）存储数据点改变事件
static void zoom_chart_y_A(float scale_factor_y_A)
{
    lv_chart_set_axis_range(chart,LV_CHART_AXIS_PRIMARY_Y, -4096 * scale_factor_y_A , 4096 * scale_factor_y_A);
}
// 缩放视图大小改变事件
static void zoom_chart_zoom(float scale_factor_zoom)
{
     lv_obj_t * parent = lv_obj_get_parent(chart);

    // 父容器的可视区域大小
    lv_coord_t view_w = 260;
    lv_coord_t view_h = 200;

    // 获取当前滚动的偏移量
    lv_coord_t scroll_x = lv_obj_get_scroll_x(parent);
    lv_coord_t scroll_y = lv_obj_get_scroll_y(parent);

    // 记录旧的缩放比例
    static float old_scale = 1.0f;

    // 计算可视区域中心点在旧图表的位置
    float center_content_x = scroll_x + view_w / 2.0f;
    float center_content_y = scroll_y + view_h / 2.0f;

    // 计算中心点在旧图表里的相对比例（
    float ratio_x = center_content_x / (260.0f * old_scale);
    float ratio_y = center_content_y / (200.0f * old_scale);

    // 执行缩放
    float new_w = (lv_coord_t)(view_w * scale_factor_zoom);
    float new_h = (lv_coord_t)(view_h * scale_factor_zoom);
    lv_obj_set_size(chart, new_w, new_h);

    // 强制刷新布局，父容器知道子容器的大小变化，否则父容器的滚动范围无法快速刷新变化 影响中心坐标计算
    lv_obj_update_layout(parent);

    // 按相同比例计算中心点在新图表里的位置
    float new_center_x = ratio_x * new_w;
    float new_center_y = ratio_y * new_h;

    // 反推出新的滚动位置
    lv_coord_t new_scroll_x = (lv_coord_t)(new_center_x - view_w / 2.0f);
    lv_coord_t new_scroll_y = (lv_coord_t)(new_center_y - view_h / 2.0f);

    // 更新缩放记录
    old_scale = scale_factor_zoom;

    // 执行滚动
    lv_obj_scroll_to(parent, new_scroll_x, new_scroll_y, LV_ANIM_OFF);
}

// V/div的挡位事件
static void dropdown_v_cb(lv_event_t * e)
{
    // 获取索引下标
    lv_obj_t *dropdown_v_A = lv_event_get_target(e);
    uint8_t index = lv_dropdown_get_selected(dropdown_v_A);
    if(index == 0 ) current_scale_y_v = 1.0f;
    if(index == 1 ) current_scale_y_v = 0.5f;
    if(index == 2 ) current_scale_y_v = 0.25f;
    if(index == 3 ) current_scale_y_v = 0.125f;

    zoom_chart_y_v(current_scale_y_v);
}
// A/div的挡位事件
static void dropdown_A_cb(lv_event_t * e)
{
    lv_obj_t *dropdown_v_A = lv_event_get_target(e);
    uint8_t index = lv_dropdown_get_selected(dropdown_v_A);
    if(index == 0 ) current_scale_y_A = 1.0f;
    if(index == 1 ) current_scale_y_A = 0.5f;
    if(index == 2 ) current_scale_y_A = 0.25f;

    zoom_chart_y_A(current_scale_y_A);

}
// Time/div的挡位事件
static void dropdown_t_cb(lv_event_t * e)
{
    // 获取索引下标
    lv_obj_t *dropdown_t = lv_event_get_target(e);
    uint8_t index = lv_dropdown_get_selected(dropdown_t);
    if(index == 0 && current_scale_x != 1.0f) {current_scale_x = 1.0f;zoom_chart_x_time(current_scale_x);}
    if(index == 1 && current_scale_x != 0.5f) {current_scale_x = 0.5f;zoom_chart_x_time(current_scale_x);}
    if(index == 2 && current_scale_x != 0.25f) {current_scale_x = 0.25f;zoom_chart_x_time(current_scale_x);}
    if(index == 3 && current_scale_x != 0.125f) {current_scale_x = 0.125f;zoom_chart_x_time(current_scale_x);}

}
// 缩放百分比的挡位事件
static void dropdown_zoom_cb(lv_event_t * e)
{
    // 获取索引下标
    lv_obj_t *dropdown_zoom = lv_event_get_target(e);
    uint8_t index = lv_dropdown_get_selected(dropdown_zoom);
    if(index == 0)current_scale_zoom = 1.0f;
    if(index == 1)current_scale_zoom = 1.5f;
    if(index == 2)current_scale_zoom = 2.0f;
    if(index == 3)current_scale_zoom = 2.5f;

    zoom_chart_zoom(current_scale_zoom);
}
// 暂停按钮的触发事件
static void btn_stop_event_cb2(lv_event_t * e)
{
    static bool pause_flag = false;
    if(pause_flag == false)
    {
        lv_timer_pause(timer1);
        pause_flag = true;
    }
    else
    {
        lv_timer_resume(timer1);
        pause_flag = false;
    }

}
// Back按钮的返回事件
static void btn_back_event_cb2(lv_event_t * e)
{
    lv_obj_t * btn = lv_event_get_target(e);
    lv_obj_t * parent = lv_obj_get_parent(btn);
    lv_obj_t * tv = lv_obj_get_parent(parent);
    lv_tileview_set_tile_by_index(tv,0,0,LV_ANIM_OFF);
}
// Back2(Data按钮）的返回事件
static void btn_back2_event_cb2(lv_event_t * e)
{
    lv_obj_t * btn = lv_event_get_target(e);
    lv_obj_t * parent = lv_obj_get_parent(btn);
    lv_obj_t * tv = lv_obj_get_parent(parent);
    lv_tileview_set_tile_by_index(tv,0,1,LV_ANIM_OFF);

    state_machine.flag_t.data_ui_flag = 0;  
}
// Back3（FFT分析按钮）的返回事件   
static void btn_back3_event_cb2(lv_event_t * e)
{
    lv_obj_t * btn = lv_event_get_target(e);
    lv_obj_t * parent = lv_obj_get_parent(btn);
    lv_obj_t * tv = lv_obj_get_parent(parent);
    lv_tileview_set_tile_by_index(tv,0,1,LV_ANIM_OFF);
    state_machine.flag_t.FFT_en = 0;		//禁用FFT分析   

}
// Back4按钮的返回事件
static void btn_back4_event_cb2(lv_event_t * e)
{
    lv_obj_t * btn = lv_event_get_target(e);
    lv_obj_t * parent = lv_obj_get_parent(btn);
    lv_obj_t * tv = lv_obj_get_parent(parent);
    lv_tileview_set_tile_by_index(tv,0,0,LV_ANIM_OFF);
}
// Data按钮的触发界面事件
static void btn_data_event_cb2(lv_event_t * e)
{
    lv_obj_t * btn = lv_event_get_target(e);
    lv_obj_t * parent = lv_obj_get_parent(btn);
    lv_obj_t * tv = lv_obj_get_parent(parent);
    lv_tileview_set_tile_by_index(tv,1,1,LV_ANIM_OFF);


    state_machine.flag_t.data_ui_flag = 1;  
}
// Display按钮的触发界面事件
static void btn_display_event_cb2(lv_event_t * e)
{
    lv_obj_t * btn = lv_event_get_target(e);
    lv_obj_t * parent = lv_obj_get_parent(btn);
    lv_obj_t * tv = lv_obj_get_parent(parent);
    lv_tileview_set_tile_by_index(tv,0,1,LV_ANIM_OFF);
}
// Settings按钮的触发界面事件
static void btn_settings_event_cb2(lv_event_t * e)
{
    lv_obj_t * btn = lv_event_get_target(e);
    lv_obj_t * parent = lv_obj_get_parent(btn);
    lv_obj_t * tv = lv_obj_get_parent(parent);
    lv_tileview_set_tile_by_index(tv,1,2,LV_ANIM_OFF);
}
// Sys 按钮的触发事件
static void btn_Sys_event_cb2(lv_event_t * e)
{
    Sys_state = !Sys_state;  // 切换状态

    if(Sys_state) {
        lv_label_set_text(label_Sys_state, "ON");
        lv_obj_set_style_text_color(label_Sys_state, lv_color_hex(0x90EE90), LV_PART_MAIN);  // 绿色
        lv_obj_remove_flag(btn_Fan, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(btn_PV, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(btn_INV, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(chinese_Fan, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(chinese_PV, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(chinese_INV, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(label_Fan_state, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(label_PV_state, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(label_INV_state, LV_OBJ_FLAG_HIDDEN);
        // 这里加上实际开电池的代码
				state_machine.flag_t.start_flag = 1;
    } else {
        lv_label_set_text(label_Sys_state, "OFF");
        lv_obj_set_style_text_color(label_Sys_state, lv_color_hex(0xFF6666), LV_PART_MAIN);  // 红色表示关闭
        lv_obj_add_flag(btn_Fan, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(btn_PV, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(btn_INV, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(chinese_Fan, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(chinese_PV, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(chinese_INV, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(label_Fan_state, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(label_PV_state, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(label_INV_state, LV_OBJ_FLAG_HIDDEN);

        lv_label_set_text(label_Fan_state, "OFF");
        lv_obj_set_style_text_color(label_Fan_state, lv_color_hex(0xFF6666), LV_PART_MAIN);  // 红色表示关闭
        lv_label_set_text(label_PV_state, "OFF");
        lv_obj_set_style_text_color(label_PV_state, lv_color_hex(0xFF6666), LV_PART_MAIN);  // 红色表示关闭
        lv_label_set_text(label_INV_state, "OFF");
        lv_obj_set_style_text_color(label_INV_state, lv_color_hex(0xFF6666), LV_PART_MAIN);  // 红色表示关闭
        // 这里加上实际关电池的代码  并且统一关掉 风扇 MPPT 逆变 的 代码
				Shut_ALL();
				state_machine.flag_t.start_flag = 0;
				state_machine.flag_t.grid_flag = 0;
				state_machine.flag_t.PV_start_flag = 0; 
				state_machine.flag_t.start_fan_flag = 0;  
				state_machine.current_state = STATE_INIT;

    }
}
// Fan 按钮的触发事件
static void btn_Fan_event_cb2(lv_event_t * e)
{
    Fan_state = !Fan_state;  // 切换状态

    if(Fan_state) {
        lv_label_set_text(label_Fan_state, "ON");
        lv_obj_set_style_text_color(label_Fan_state, lv_color_hex(0x90EE90), LV_PART_MAIN);  // 绿色
        // 这里加上实际 开风扇 的代码
				state_machine.flag_t.start_fan_flag = 1;  

    } else {
        lv_label_set_text(label_Fan_state, "OFF");
        lv_obj_set_style_text_color(label_Fan_state, lv_color_hex(0xFF6666), LV_PART_MAIN);  // 红色表示关闭
        // 这里加上实际 关风扇 的代码
				state_machine.flag_t.start_fan_flag = 0;  

    }
}
// PV 按钮的触发事件
static void btn_PV_event_cb2(lv_event_t * e)
{
    PV_state = !PV_state;  // 切换状态

    if(PV_state) {
        lv_label_set_text(label_PV_state, "ON");
        lv_obj_set_style_text_color(label_PV_state, lv_color_hex(0x90EE90), LV_PART_MAIN);  // 绿色
        // 这里加上实际 开光伏 的代码
				state_machine.flag_t.PV_start_flag = 1; 

    } else {
        lv_label_set_text(label_PV_state, "OFF");
        lv_obj_set_style_text_color(label_PV_state, lv_color_hex(0xFF6666), LV_PART_MAIN);  // 红色表示关闭
        // 这里加上实际 关光伏 的代码
				Shut_PV();
				state_machine.flag_t.PV_start_flag = 0; 

    }
}
// INV 按钮的触发事件
static void btn_INV_event_cb2(lv_event_t * e)
{
    INV_state = !INV_state;  // 切换状态

    if(INV_state) {
        lv_label_set_text(label_INV_state, "ON");
        lv_obj_set_style_text_color(label_INV_state, lv_color_hex(0x90EE90), LV_PART_MAIN);  // 绿色
        // 这里加上实际 使能逆变器 的代码
				state_machine.flag_t.grid_flag = 1;

    } else {
        lv_label_set_text(label_INV_state, "OFF");
        lv_obj_set_style_text_color(label_INV_state, lv_color_hex(0xFF6666), LV_PART_MAIN);  // 红色表示关闭
        // 这里加上实际 关闭逆变器 的代码
				Shut_INV();
				state_machine.flag_t.grid_flag = 0;
				state_machine.current_state = STATE_BAT_START;
				INV_Init();

    }
}
// liwang 按钮的触发事件
static void btn_liwang_event_cb2(lv_event_t * e)
{
    liwang_state = !liwang_state;  // 切换状态

    if(liwang_state) {
        lv_label_set_text(label_liwang," 离网 ");
        lv_obj_set_style_text_color(label_liwang, lv_color_hex(0xFFF8B0), LV_PART_MAIN);  // 黄色
        lv_obj_add_flag(btn_auto, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(btn_output, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(btn_add, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(btn_reduce, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(btn_set, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(label_p_val, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(label_set_val, LV_OBJ_FLAG_HIDDEN);
        // 这里加上实际 设置离网 的代码
        state_machine.run_mode = PV_MODE_OFF_GRID;  
    } else {
        lv_label_set_text(label_liwang," 并网 ");
        lv_obj_set_style_text_color(label_liwang, lv_color_hex(0x90EE90), LV_PART_MAIN);  // 绿色
        lv_obj_remove_flag(btn_auto, LV_OBJ_FLAG_HIDDEN);
        if(!auto_state){
            if(lv_obj_has_flag(btn_output, LV_OBJ_FLAG_HIDDEN))
            lv_obj_remove_flag(btn_output, LV_OBJ_FLAG_HIDDEN);
            if(lv_obj_has_flag(btn_add, LV_OBJ_FLAG_HIDDEN))
            lv_obj_remove_flag(btn_add, LV_OBJ_FLAG_HIDDEN);
            if(lv_obj_has_flag(btn_reduce, LV_OBJ_FLAG_HIDDEN))
            lv_obj_remove_flag(btn_reduce, LV_OBJ_FLAG_HIDDEN);
            if(lv_obj_has_flag(btn_set, LV_OBJ_FLAG_HIDDEN))
            lv_obj_remove_flag(btn_set, LV_OBJ_FLAG_HIDDEN);
            if(lv_obj_has_flag(label_p_val, LV_OBJ_FLAG_HIDDEN))
            lv_obj_remove_flag(label_p_val, LV_OBJ_FLAG_HIDDEN);
            if(lv_obj_has_flag(label_set_val, LV_OBJ_FLAG_HIDDEN))
            lv_obj_remove_flag(label_set_val, LV_OBJ_FLAG_HIDDEN);
        }
        // 这里加上实际 设置并网 的代码
        state_machine.run_mode = PV_MODE_ON_GRID;  
    }
}
// auto 按钮的触发事件
static void btn_auto_event_cb2(lv_event_t * e)
{
    auto_state = !auto_state;  // 切换状态

    if(auto_state) {
        lv_label_set_text(label_auto," 自动功率分配 ");
        lv_obj_set_style_text_color(label_auto, lv_color_hex(0x90EE90), LV_PART_MAIN);  // 绿色
        lv_obj_add_flag(btn_output, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(btn_add, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(btn_reduce, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(btn_set, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(label_p_val, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(label_set_val, LV_OBJ_FLAG_HIDDEN);

        // 这里加上实际 自动功率分配 的代码
        state_machine.flag_t.auto_dispatch_en = 1;  
        

    } else {
        lv_label_set_text(label_auto," 指定功率分配 ");
        lv_obj_set_style_text_color(label_auto, lv_color_hex(0xFFF8B0), LV_PART_MAIN);  // 黄色
        lv_obj_remove_flag(btn_output, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(btn_add, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(btn_reduce, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(btn_set, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(label_p_val, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(label_set_val, LV_OBJ_FLAG_HIDDEN);
        // 这里加上实际 指定功率分配 的代码
        state_machine.flag_t.auto_dispatch_en = 0;      
        control_param.Pref = 50.0f;
    }
}
// reduce 按钮的触发事件
static void btn_reduce_event_cb2(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_CLICKED || code == LV_EVENT_LONG_PRESSED_REPEAT)
    {
        // 不管是短按还是长按，都减1
        if(power_val > 0)
        {
            power_val -= 1;
            lv_label_set_text_fmt(label_p_val, "%d", power_val);
        }

    }
}
// add 按钮的触发事件
static void btn_add_event_cb2(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_CLICKED || code == LV_EVENT_LONG_PRESSED_REPEAT)
    {
        // 不管是短按还是长按，都加1
        if(power_val < 100)
        {
            power_val += 1;
            lv_label_set_text_fmt(label_p_val, "%d", power_val);
        }

    }
}
// output 按钮的触发事件
static void btn_output_event_cb2(lv_event_t * e)
{
    output_state = !output_state;  // 切换状态

    if(output_state) {
        lv_label_set_text(label_output," 吸收 ");
        // 这里加上实际吸收的代码
        state_machine.flag_t.out_or_in_power_flag = 1;  
    } else {
        lv_label_set_text(label_output," 输出 ");
        // 这里加上实际输出的代码
        state_machine.flag_t.out_or_in_power_flag = 0;  

    }
}
// SET 按钮的触发事件
static void btn_set_event_cb2(lv_event_t * e)
{
    lv_label_set_text_fmt(label_set_val, " Power: %d w", power_val);
    // 这里加上实际设置功率的代码
    if(state_machine.flag_t.out_or_in_power_flag == 0)  // 输出 
    {
        control_param.Pref = power_val; 
    }
    else                                                // 输入 
    {
        control_param.Pref = -power_val; 
    }
}

// FFT按钮触发的事件
static void btn_FFT_event_cb2(lv_event_t * e)
{
    lv_obj_t * btn = lv_event_get_target(e);
    lv_obj_t * parent = lv_obj_get_parent(btn);
    lv_obj_t * tv = lv_obj_get_parent(parent);
    lv_tileview_set_tile_by_index(tv,0,2,LV_ANIM_OFF);

	state_machine.flag_t.FFT_en = 1;		//启用FFT分析

}
// 右移动按钮触发的事件
static void scroll_right_cb2(lv_event_t * e)
{
     lv_coord_t current_x = lv_obj_get_scroll_x(fft_background);
    lv_coord_t max_x = 260;
    lv_coord_t new_x = current_x + 65;
    if(new_x > max_x) new_x = max_x;
    lv_obj_scroll_to(fft_background, new_x, 0, LV_ANIM_OFF);
}
//左移动按钮触发的事件
static void scroll_left_cb2(lv_event_t * e)
{
    lv_coord_t current_x = lv_obj_get_scroll_x(fft_background);
    lv_coord_t new_x = current_x - 65;
    if(new_x < 0) new_x = 0;
    lv_obj_scroll_to(fft_background, new_x, 0, LV_ANIM_OFF);
}
// 模式切换按钮触发的事件
static void btn_mode_event_cb2(lv_event_t * e)
{
    _index = (_index + 1) % 7;
    switch_data_source(_index);
}

// //模式切换操作
static void switch_mode_change(void)
{
    if(_index == 0)
    {
        lv_dropdown_set_options(dropdown_v_A,"16.5V\n""8V\n""4V\n""2V");//切换回电压选项
        lv_obj_remove_event_cb(dropdown_v_A,dropdown_A_cb);
        lv_obj_add_event_cb(dropdown_v_A, dropdown_v_cb,LV_EVENT_VALUE_CHANGED, NULL);
        lv_chart_set_axis_range(chart,LV_CHART_AXIS_PRIMARY_Y, -4096, 4096); //重置y轴电压模式

    }

    if(_index == 1)
    {
        lv_dropdown_set_options(dropdown_v_A,"24.8V\n""12.5V\n""6.25V\n""3V");//切换回电压选项
        lv_chart_set_axis_range(chart,LV_CHART_AXIS_PRIMARY_Y, -4096, 4096); //重置y轴电压模式

    }

    if(_index == 2)
    {
        lv_dropdown_set_options(dropdown_v_A,"6.8V\n""3.4V\n""1.7V\n""0.8V");//切换回电压选项
        lv_chart_set_axis_range(chart,LV_CHART_AXIS_PRIMARY_Y, -4096, 4096); //重置y轴电压模式

    }

    if(_index == 4)
    {
        lv_dropdown_set_options(dropdown_v_A,"6.6A\n""3.3A\n""1.6A");
        lv_obj_remove_event_cb(dropdown_v_A,dropdown_v_cb);
        lv_obj_add_event_cb(dropdown_v_A, dropdown_A_cb,LV_EVENT_VALUE_CHANGED, NULL);
        lv_chart_set_axis_range(chart,LV_CHART_AXIS_PRIMARY_Y, -4096, 4096); //重置y轴电流模式
    }

}

//渠道切换的操作总和
void switch_data_source(uint8_t index)
{
        switch(index){
        case 0 :
        lv_label_set_text(chinese_channal," 母线电压 ");
        lv_obj_set_pos(chinese_channal,0,12);

        switch_mode_change();
        break;

        case 1 :
        lv_label_set_text(chinese_channal," 输出电压 ");
        lv_obj_set_pos(chinese_channal,0,12);

        switch_mode_change();
        break;

        case 2 :
        lv_label_set_text(chinese_channal," 电池电压 ");
        lv_obj_set_pos(chinese_channal,0,12);

        switch_mode_change();
        break;

        case 3 :
        lv_label_set_text(chinese_channal," 光伏电压 ");
        lv_obj_set_pos(chinese_channal,0,12);
        break;

        case 4 :
        lv_label_set_text(chinese_channal," 电感电流 ");
        lv_obj_set_pos(chinese_channal,0,12);
        switch_mode_change();
        break;

        case 5 :
        lv_label_set_text(chinese_channal," 电池电流 ");
        lv_obj_set_pos(chinese_channal,0,12);
        break;

        case 6 :
        lv_label_set_text(chinese_channal," 光伏电流 ");
        lv_obj_set_pos(chinese_channal,0,12);
        break;

    default:
        break;
    }
}

//正弦波发生器
void add_scr_data(lv_timer_t * t)
{
    buf_get_latest2(temp, current_point_count);

		lv_chart_set_series_ext_y_array(chart,series1,temp);
}

//数据传输
static lv_coord_t chart_data[26];  // 静态数组，只分配一次

void add_fft_data(lv_timer_t * t)
{
    for(int i = 0; i < 26; i++) 
    {
        lv_coord_t val = harmonic_analyzer.result.harmonics[i] * 100; //*100 百分比
        chart_data[i] = val;
    }

    lv_label_set_text_fmt(label_temp_val,"%.2f",control_param.TEMP);
    lv_label_set_text_fmt(label_SOC_val,"%.2f",control_param.SOC);
    lv_label_set_text_fmt(label_current_Wh_val,"%.5f",control_param.current_Wh);
    lv_label_set_text_fmt(label_BUS_V_val,"%.2f",sensor_data.BUS_V);
    lv_label_set_text_fmt(label_UO_val,"%.2f",rms_UO.RMS_Value);
    lv_label_set_text_fmt(label_BAT_V_val,"%.2f",sensor_data.BAT_V);
    lv_label_set_text_fmt(label_PV_V_val,"%.2f",sensor_data.PV_V);
    lv_label_set_text_fmt(label_RMS_IL_val,"%.2f",control_param.RMS_IL);
    lv_label_set_text_fmt(label_BAT_I_val,"%.2f",control_param.filter_BAT_I);
    lv_label_set_text_fmt(label_PV_I_val,"%.2f",sensor_data.PV_I);
    lv_label_set_text_fmt(label_grid_p_val,"%.2f",pq.state.P);
    lv_label_set_text_fmt(label_PV_p_val,"%.2f",control_param.MPPT_P);


    lv_label_set_text_fmt(label_THD_value, "%.2f%%", harmonic_analyzer.result.THD);//THD数据值同步更新
    lv_chart_set_series_ext_y_array(chart_fft, series2, chart_data);
    lv_chart_refresh(chart_fft);
}


//组件建设
void user_chart2_create(void)
{
    //实现一个简单的不带刻度的折线图
    //1.获取屏幕
    screen = lv_screen_active();
    lv_obj_set_style_pad_all(screen, 0, LV_PART_MAIN);
    //1.1 创建瓦片屏幕
    lv_obj_t * tv = lv_tileview_create(screen); //瓦片屏幕

    lv_obj_remove_style(tv,0,LV_PART_SCROLLBAR);

    lv_obj_t * scr_master = lv_tileview_add_tile(tv,0,0,LV_DIR_NONE);//菜单界面瓦片
    lv_obj_set_style_bg_opa(scr_master, LV_OPA_COVER, LV_PART_MAIN); // 保证不透明
    lv_obj_set_style_bg_color(scr_master,lv_color_hex(0x001927),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(scr_master,lv_color_hex(0x01293f),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(scr_master,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直

    lv_obj_t * scr_display = lv_tileview_add_tile(tv,0,1,LV_DIR_NONE);//示波器界面瓦片
    lv_obj_set_style_bg_opa(scr_display, LV_OPA_COVER, LV_PART_MAIN); // 保证不透明
    lv_obj_set_style_bg_color(scr_display,lv_color_hex(0x001927),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(scr_display,lv_color_hex(0x01293f),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(scr_display,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直渐变

    lv_obj_t * scr_data = lv_tileview_add_tile(tv,1,1,LV_DIR_NONE);//数据界面瓦片
    lv_obj_set_style_bg_opa(scr_data, LV_OPA_COVER, LV_PART_MAIN); // 保证不透明
    lv_obj_set_style_bg_color(scr_data,lv_color_hex(0x001927),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(scr_data,lv_color_hex(0x01293f),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(scr_data,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直渐变

    lv_obj_t * scr_FFT = lv_tileview_add_tile(tv,0,2,LV_DIR_NONE);//数据界面瓦片
    lv_obj_set_style_bg_opa(scr_FFT, LV_OPA_COVER, LV_PART_MAIN); // 保证不透明
    lv_obj_set_style_bg_color(scr_FFT,lv_color_hex(0x001927),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(scr_FFT,lv_color_hex(0x01293f),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(scr_FFT,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直渐变

    lv_obj_t * scr_settings = lv_tileview_add_tile(tv,1,2,LV_DIR_NONE);//设置启动界面瓦片
    lv_obj_set_style_bg_opa(scr_settings, LV_OPA_COVER, LV_PART_MAIN); // 保证不透明
    lv_obj_set_style_bg_color(scr_settings,lv_color_hex(0x001927),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(scr_settings,lv_color_hex(0x01293f),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(scr_settings,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直渐变

    //1.2 设置子屏幕(图表父容器)大小 颜色
    scr_chart = lv_obj_create(scr_display);
    lv_obj_set_size(scr_chart,260,200);
    lv_obj_set_pos(scr_chart,5,40);
    lv_obj_set_style_bg_color(scr_chart,lv_color_hex(0x082336),LV_PART_MAIN);
    lv_obj_set_style_border_width(scr_chart,0,LV_PART_MAIN);

    //1.3 设置子屏幕容器可滚动查看整个图表(一般已经是默认)
    lv_obj_set_scrollbar_mode(scr_chart,LV_SCROLLBAR_MODE_ACTIVE);
    lv_obj_set_scroll_dir(scr_chart, LV_DIR_ALL);  // 允许水平和垂直滚动

    //1.4 清除子屏幕内边距和圆角和滚轮
    lv_obj_set_style_pad_all(scr_chart, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(scr_chart, 0, LV_PART_MAIN);
    lv_obj_remove_style(scr_chart,0,LV_PART_SCROLLBAR);


    #pragma region 1.5 创建文本
     lv_obj_t * chinese = lv_label_create(scr_data);
    lv_obj_set_style_text_font(chinese,&noto_sans_sc_16,0);
    lv_label_set_text(chinese," 母线电压: ");
    lv_obj_set_style_text_color(chinese, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(chinese,10,15);

    chinese = lv_label_create(scr_data);
    lv_obj_set_style_text_font(chinese,&noto_sans_sc_16,0);
    lv_label_set_text(chinese," 输出电压: ");
    lv_obj_set_style_text_color(chinese, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(chinese,10,35);

    chinese = lv_label_create(scr_data);
    lv_obj_set_style_text_font(chinese,&noto_sans_sc_16,0);
    lv_label_set_text(chinese," 电池电压: ");
    lv_obj_set_style_text_color(chinese, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(chinese,10,55);

    chinese = lv_label_create(scr_data);
    lv_obj_set_style_text_font(chinese,&noto_sans_sc_16,0);
    lv_label_set_text(chinese," 光伏电压: ");
    lv_obj_set_style_text_color(chinese, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(chinese,10,75);

    chinese = lv_label_create(scr_data);
    lv_obj_set_style_text_font(chinese,&noto_sans_sc_16,0);
    lv_label_set_text(chinese," 电感电流: ");
    lv_obj_set_style_text_color(chinese, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(chinese,10,95);

    chinese = lv_label_create(scr_data);
    lv_obj_set_style_text_font(chinese,&noto_sans_sc_16,0);
    lv_label_set_text(chinese," 电池电流: ");
    lv_obj_set_style_text_color(chinese, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(chinese,10,115);

    chinese = lv_label_create(scr_data);
    lv_obj_set_style_text_font(chinese,&noto_sans_sc_16,0);
    lv_label_set_text(chinese," 光伏电流: ");
    lv_obj_set_style_text_color(chinese, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(chinese,10,135);

    chinese = lv_label_create(scr_master);
    lv_obj_set_style_text_font(chinese,&noto_sans_sc_24,0);
    lv_label_set_text(chinese," 主菜单 ");
    lv_obj_set_style_text_color(chinese, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(chinese,25,20);

    chinese = lv_label_create(scr_data);
    lv_obj_set_style_text_font(chinese,&noto_sans_sc_16,0);
    lv_label_set_text(chinese," 并网功率: ");
    lv_obj_set_style_text_color(chinese, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(chinese,10,155);

    chinese = lv_label_create(scr_data);
    lv_obj_set_style_text_font(chinese,&noto_sans_sc_16,0);
    lv_label_set_text(chinese," 光伏功率: ");
    lv_obj_set_style_text_color(chinese, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(chinese,10,175);

    chinese = lv_label_create(scr_master);
    lv_obj_set_style_text_font(chinese,&noto_sans_sc_16,0);
    lv_label_set_text(chinese," 温度: ");
    lv_obj_set_style_text_color(chinese, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(chinese,10,155);

    chinese = lv_label_create(scr_master);
    lv_obj_set_style_text_font(chinese,&lv_font_montserrat_16,0);
    lv_label_set_text(chinese," SOC: ");
    lv_obj_set_style_text_color(chinese, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(chinese,10,180);

    chinese = lv_label_create(scr_master);
    lv_obj_set_style_text_font(chinese,&noto_sans_sc_16,0);
    lv_label_set_text(chinese," 发电量: ");
    lv_obj_set_style_text_color(chinese, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(chinese,10,205);

    chinese = lv_label_create(scr_master);
    lv_obj_set_style_text_font(chinese,&noto_sans_sc_16,0);
    lv_label_set_text(chinese," 系统: ");
    lv_obj_set_style_text_color(chinese, lv_color_hex(0xFFFACD), LV_PART_MAIN);
    lv_obj_set_pos(chinese,140,25);

    label_Sys_state = lv_label_create(scr_master);
    lv_obj_set_style_text_font(label_Sys_state,&lv_font_montserrat_16,0);
    lv_label_set_text(label_Sys_state,"OFF");
    lv_obj_set_style_text_color(label_Sys_state, lv_color_hex(0xFF6666), LV_PART_MAIN);
    lv_obj_set_pos(label_Sys_state,185,25);

    chinese_Fan = lv_label_create(scr_master);
    lv_obj_set_style_text_font(chinese_Fan,&noto_sans_sc_16,0);
    lv_label_set_text(chinese_Fan," 风扇: ");
    lv_obj_set_style_text_color(chinese_Fan, lv_color_hex(0xFFFACD), LV_PART_MAIN);
    lv_obj_set_pos(chinese_Fan,140,75);

    label_Fan_state = lv_label_create(scr_master);
    lv_obj_set_style_text_font(label_Fan_state,&lv_font_montserrat_16,0);
    lv_label_set_text(label_Fan_state,"OFF");
    lv_obj_set_style_text_color(label_Fan_state, lv_color_hex(0xFF6666), LV_PART_MAIN);
    lv_obj_set_pos(label_Fan_state,185,75);

    chinese_PV = lv_label_create(scr_master);
    lv_obj_set_style_text_font(chinese_PV,&noto_sans_sc_16,0);
    lv_label_set_text(chinese_PV," 光伏: ");
    lv_obj_set_style_text_color(chinese_PV, lv_color_hex(0xFFFACD), LV_PART_MAIN);
    lv_obj_set_pos(chinese_PV,140,125);

    label_PV_state = lv_label_create(scr_master);
    lv_obj_set_style_text_font(label_PV_state,&lv_font_montserrat_16,0);
    lv_label_set_text(label_PV_state,"OFF");
    lv_obj_set_style_text_color(label_PV_state, lv_color_hex(0xFF6666), LV_PART_MAIN);
    lv_obj_set_pos(label_PV_state,185,125);

    chinese_INV  = lv_label_create(scr_master);
    lv_obj_set_style_text_font(chinese_INV,&noto_sans_sc_16,0);
    lv_label_set_text(chinese_INV," 逆变: ");
    lv_obj_set_style_text_color(chinese_INV, lv_color_hex(0xFFFACD), LV_PART_MAIN);
    lv_obj_set_pos(chinese_INV,140,175);

    label_INV_state = lv_label_create(scr_master);
    lv_obj_set_style_text_font(label_INV_state,&lv_font_montserrat_16,0);
    lv_label_set_text(label_INV_state,"OFF");
    lv_obj_set_style_text_color(label_INV_state, lv_color_hex(0xFF6666), LV_PART_MAIN);
    lv_obj_set_pos(label_INV_state,185,175);

    chinese_channal = lv_label_create(scr_display);
    lv_obj_set_style_text_font(chinese_channal,&noto_sans_sc_14,0);
    lv_label_set_text(chinese_channal," 母线电压 ");
    lv_obj_set_style_text_color(chinese_channal, lv_color_hex(0xFFFACD), LV_PART_MAIN);
    lv_obj_set_pos(chinese_channal,0,12);

    //data界面数据单位

    label_BUS_V_val = lv_label_create(scr_data);
    lv_obj_t * uint = lv_label_create(scr_data);
    lv_obj_set_style_text_font(label_BUS_V_val,&lv_font_montserrat_16,0);
    lv_obj_set_style_text_font(uint,&lv_font_montserrat_16,0);
    lv_label_set_text_fmt(label_BUS_V_val,"%.2f",sensor_data.BUS_V);
    lv_label_set_text(uint,"V");
    lv_obj_set_style_text_color(label_BUS_V_val, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_style_text_color(uint, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(label_BUS_V_val,150,15);
    lv_obj_set_pos(uint,215,15);

    label_UO_val = lv_label_create(scr_data);
    uint = lv_label_create(scr_data);
    lv_obj_set_style_text_font(label_UO_val,&lv_font_montserrat_16,0);
    lv_obj_set_style_text_font(uint,&lv_font_montserrat_16,0);
    lv_label_set_text_fmt(label_UO_val,"%.2f",sensor_data.UO);
    lv_label_set_text(uint,"V");
    lv_obj_set_style_text_color(label_UO_val, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_style_text_color(uint, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(label_UO_val,150,35);
    lv_obj_set_pos(uint,215,35);

    label_BAT_V_val = lv_label_create(scr_data);
    uint = lv_label_create(scr_data);
    lv_obj_set_style_text_font(label_BAT_V_val,&lv_font_montserrat_16,0);
    lv_obj_set_style_text_font(uint,&lv_font_montserrat_16,0);
    lv_label_set_text_fmt(label_BAT_V_val,"%.2f",sensor_data.BAT_V);
    lv_label_set_text(uint,"V");
    lv_obj_set_style_text_color(label_BAT_V_val, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_style_text_color(uint, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(label_BAT_V_val,150,55);
    lv_obj_set_pos(uint,215,55);

    label_PV_V_val = lv_label_create(scr_data);
    uint = lv_label_create(scr_data);
    lv_obj_set_style_text_font(label_PV_V_val,&lv_font_montserrat_16,0);
    lv_obj_set_style_text_font(uint,&lv_font_montserrat_16,0);
    lv_label_set_text_fmt(label_PV_V_val,"%.2f",sensor_data.PV_V);
    lv_label_set_text(uint,"V");
    lv_obj_set_style_text_color(label_PV_V_val, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_style_text_color(uint, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(label_PV_V_val,150,75);
    lv_obj_set_pos(uint,215,75);

    label_RMS_IL_val = lv_label_create(scr_data);
    uint = lv_label_create(scr_data);
    lv_obj_set_style_text_font(label_RMS_IL_val,&lv_font_montserrat_16,0);
    lv_obj_set_style_text_font(uint,&lv_font_montserrat_16,0);
    lv_label_set_text_fmt(label_RMS_IL_val,"%.2f",control_param.RMS_IL);
    lv_label_set_text(uint,"A");
    lv_obj_set_style_text_color(label_RMS_IL_val, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_style_text_color(uint, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(label_RMS_IL_val,150,95);
    lv_obj_set_pos(uint,215,95);

    label_BAT_I_val = lv_label_create(scr_data);
    uint = lv_label_create(scr_data);
    lv_obj_set_style_text_font(label_BAT_I_val,&lv_font_montserrat_16,0);
    lv_obj_set_style_text_font(uint,&lv_font_montserrat_16,0);
    lv_label_set_text_fmt(label_BAT_I_val,"%.2f",sensor_data.BAT_I);
    lv_label_set_text(uint,"A");
    lv_obj_set_style_text_color(label_BAT_I_val, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_style_text_color(uint, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(label_BAT_I_val,150,115);
    lv_obj_set_pos(uint,215,115);

    label_PV_I_val = lv_label_create(scr_data);
    uint = lv_label_create(scr_data);
    lv_obj_set_style_text_font(label_PV_I_val,&lv_font_montserrat_16,0);
    lv_obj_set_style_text_font(uint,&lv_font_montserrat_16,0);
    lv_label_set_text_fmt(label_PV_I_val,"%.2f",sensor_data.PV_I);
    lv_label_set_text(uint,"A");
    lv_obj_set_style_text_color(label_PV_I_val, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_style_text_color(uint, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(label_PV_I_val,150,135);
    lv_obj_set_pos(uint,215,135);

    label_grid_p_val = lv_label_create(scr_data);
    uint = lv_label_create(scr_data);
    lv_obj_set_style_text_font(label_grid_p_val,&lv_font_montserrat_16,0);
    lv_obj_set_style_text_font(uint,&lv_font_montserrat_16,0);
    lv_label_set_text_fmt(label_grid_p_val,"%.2f",pq.state.P);
    lv_label_set_text(uint,"W");
    lv_obj_set_style_text_color(label_grid_p_val, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_style_text_color(uint, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(label_grid_p_val,150,155);
    lv_obj_set_pos(uint,215,155);

    label_PV_p_val = lv_label_create(scr_data);
    uint = lv_label_create(scr_data);
    lv_obj_set_style_text_font(label_PV_p_val,&lv_font_montserrat_16,0);
    lv_obj_set_style_text_font(uint,&lv_font_montserrat_16,0);
    lv_label_set_text_fmt(label_PV_p_val,"%.2f",control_param.MPPT_P);
    lv_label_set_text(uint,"W");
    lv_obj_set_style_text_color(label_PV_p_val, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_style_text_color(uint, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(label_PV_p_val,150,175);
    lv_obj_set_pos(uint,215,175);

    label_temp_val = lv_label_create(scr_master);
    uint = lv_label_create(scr_master);
    lv_obj_set_style_text_font(label_temp_val,&lv_font_montserrat_16,0);
    lv_obj_set_style_text_font(uint,&lv_font_montserrat_16,0);
    lv_label_set_text_fmt(label_temp_val,"%.2f",control_param.TEMP);
    lv_label_set_text(uint,"°C");
    lv_obj_set_style_text_color(label_temp_val, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_style_text_color(uint, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(label_temp_val,60,155);
    lv_obj_set_pos(uint,110,155);

    label_SOC_val = lv_label_create(scr_master);
    uint = lv_label_create(scr_master);
    lv_obj_set_style_text_font(label_SOC_val,&lv_font_montserrat_16,0);
    lv_obj_set_style_text_font(uint,&lv_font_montserrat_16,0);
    lv_label_set_text_fmt(label_SOC_val,"%.2f",control_param.SOC);
    lv_label_set_text(uint," %");
    lv_obj_set_style_text_color(label_SOC_val, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_style_text_color(uint, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(label_SOC_val,60,180);
    lv_obj_set_pos(uint,110,180);

    label_current_Wh_val = lv_label_create(scr_master);
    uint = lv_label_create(scr_master);
    lv_obj_set_style_text_font(label_current_Wh_val,&lv_font_montserrat_16,0);
    lv_obj_set_style_text_font(uint,&lv_font_montserrat_16,0);
    lv_label_set_text_fmt(label_current_Wh_val,"%.5f",control_param.current_Wh);
    lv_label_set_text(uint," Wh");
    lv_obj_set_style_text_color(label_current_Wh_val, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_style_text_color(uint, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_pos(label_current_Wh_val,75,205);
    lv_obj_set_pos(uint,140,205);


    //并网设置界面
    uint = lv_label_create(scr_settings);
    lv_obj_set_style_text_font(uint,&lv_font_montserrat_24,0);
    lv_label_set_text(uint,"Grid Mode:");
    lv_obj_set_style_text_color(uint, lv_color_hex(0xD3D3D3), LV_PART_MAIN);
    lv_obj_set_pos(uint,15,10);

    label_p_val = lv_label_create(scr_settings);
    lv_obj_set_style_text_font(label_p_val,&lv_font_montserrat_16,0);
    lv_label_set_text_fmt(label_p_val, "%d", power_val);
    lv_obj_set_style_text_color(label_p_val, lv_color_hex(0xFFFACD), LV_PART_MAIN);
    lv_obj_set_pos(label_p_val,169,180);

    label_set_val = lv_label_create(scr_settings);
    lv_obj_set_style_text_font(label_set_val,&lv_font_montserrat_16,0);
    lv_label_set_text_fmt(label_set_val, " Power: %d w", power_val);
    lv_obj_set_style_text_color(label_set_val, lv_color_hex(0xFFFACD), LV_PART_MAIN);
    lv_obj_set_pos(label_set_val,180,120);


    #pragma endregion

    //2.创建图表
    chart = lv_chart_create(scr_chart);

    //2.1修改图表的内边距大小和圆角
    lv_obj_set_style_pad_all(chart,0,LV_PART_MAIN);
    lv_obj_set_style_radius(chart, 0, LV_PART_MAIN);
    lv_obj_set_style_border_width(chart,0,LV_PART_MAIN);

    //2.2修改图表的网格背景颜色 和 网格线颜色
    lv_obj_set_style_bg_color(chart,lv_color_hex(0x000a18),LV_PART_MAIN);
    lv_obj_set_style_line_color(chart, lv_color_hex(0x1f516e), LV_PART_MAIN);

    #pragma region 2.3 创建按钮
    //2.3创建 stop 按钮 进行截止
    lv_obj_t *btn_stop = lv_btn_create(scr_display);
    lv_obj_set_size(btn_stop,50,38);
    lv_obj_align(btn_stop,LV_ALIGN_TOP_RIGHT,-3,43);
    lv_obj_set_style_bg_color(btn_stop,lv_color_hex(0x001927),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(btn_stop,lv_color_hex(0x01293f),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(btn_stop,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直
    lv_obj_set_style_shadow_width(btn_stop,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(btn_stop, lv_color_hex(0x4678A5), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn_stop,1,LV_PART_MAIN);
    lv_obj_t * label_stop = lv_label_create(btn_stop);
    lv_label_set_text(label_stop,"Stop");
    lv_obj_center(label_stop);
    lv_obj_add_event_cb(btn_stop,btn_stop_event_cb2,LV_EVENT_CLICKED,NULL);

    //2.3.1 创建 back 按钮 返回主菜单
    lv_obj_t *btn_back = lv_btn_create(scr_display);
    lv_obj_set_size(btn_back,50,38);
    lv_obj_align(btn_back,LV_ALIGN_TOP_RIGHT,-3,3);
    lv_obj_set_style_bg_color(btn_back,lv_color_hex(0x001927),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(btn_back,lv_color_hex(0x01293f),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(btn_back,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直
    lv_obj_set_style_shadow_width(btn_back,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(btn_back, lv_color_hex(0x4678A5), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn_back,1,LV_PART_MAIN);
    lv_obj_t * label_back = lv_label_create(btn_back);
    lv_label_set_text(label_back,"Back");
    lv_obj_center(label_back);
    lv_obj_add_event_cb(btn_back,btn_back_event_cb2,LV_EVENT_CLICKED,NULL);

	lv_obj_t *btn_back2 = lv_btn_create(scr_data);
    lv_obj_set_size(btn_back2,50,40);
    lv_obj_align(btn_back2,LV_ALIGN_TOP_RIGHT,-3,3);
    lv_obj_set_style_bg_color(btn_back2,lv_color_hex(0x001927),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(btn_back2,lv_color_hex(0x01293f),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(btn_back2,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直
    lv_obj_set_style_shadow_width(btn_back2,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(btn_back2, lv_color_hex(0x4678A5), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn_back2,1,LV_PART_MAIN);
    lv_obj_t * label_back2 = lv_label_create(btn_back2);
    lv_label_set_text(label_back2,"Back");
    lv_obj_center(label_back2);
    lv_obj_add_event_cb(btn_back2,btn_back2_event_cb2,LV_EVENT_CLICKED,NULL);

    lv_obj_t *btn_back3 = lv_btn_create(scr_FFT);
    lv_obj_set_size(btn_back3,50,38);
    lv_obj_align(btn_back3,LV_ALIGN_TOP_RIGHT,-3,2);
    lv_obj_set_style_bg_color(btn_back3,lv_color_hex(0x001927),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(btn_back3,lv_color_hex(0x01293f),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(btn_back3,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直
    lv_obj_set_style_shadow_width(btn_back3,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(btn_back3, lv_color_hex(0x4678A5), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn_back3,1,LV_PART_MAIN);
    lv_obj_t * label_back3 = lv_label_create(btn_back3);
    lv_label_set_text(label_back3,"Back");
    lv_obj_center(label_back3);
    lv_obj_add_event_cb(btn_back3,btn_back3_event_cb2,LV_EVENT_CLICKED,NULL);

    //settings界面的返回按钮
    lv_obj_t *btn_back4 = lv_btn_create(scr_settings);
    lv_obj_set_size(btn_back4,50,38);
    lv_obj_align(btn_back4,LV_ALIGN_TOP_RIGHT,-3,2);
    lv_obj_set_style_bg_color(btn_back4,lv_color_hex(0x001927),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(btn_back4,lv_color_hex(0x01293f),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(btn_back4,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直
    lv_obj_set_style_shadow_width(btn_back4,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(btn_back4, lv_color_hex(0x4678A5), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn_back4,1,LV_PART_MAIN);
    lv_obj_t * label_back4 = lv_label_create(btn_back4);
    lv_label_set_text(label_back4,"Back");
    lv_obj_center(label_back4);
    lv_obj_add_event_cb(btn_back4,btn_back4_event_cb2,LV_EVENT_CLICKED,NULL);

    //2.3.2 创建 data 按钮 进入数据界面
    lv_obj_t *btn_data = lv_btn_create(scr_display);
    lv_obj_set_size(btn_data,50,38);
    lv_obj_align(btn_data,LV_ALIGN_TOP_RIGHT,-3,83);
    lv_obj_set_style_bg_color(btn_data,lv_color_hex(0x001927),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(btn_data,lv_color_hex(0x01293f),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(btn_data,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直
    lv_obj_set_style_shadow_width(btn_data,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(btn_data, lv_color_hex(0x4678A5), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn_data,1,LV_PART_MAIN);
    lv_obj_t * label_data = lv_label_create(btn_data);
    lv_label_set_text(label_data,"Data");
    lv_obj_center(label_data);
    lv_obj_add_event_cb(btn_data,btn_data_event_cb2,LV_EVENT_CLICKED,NULL);

    //2.3.3 创建 display按钮 从主菜单进入示波器界面
    lv_obj_t * btn_display = lv_btn_create(scr_master);
    lv_obj_set_style_radius(btn_display,3,LV_PART_MAIN);//设置圆角
    lv_obj_set_style_bg_color(btn_display,lv_color_hex(0x2b2a30),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(btn_display,lv_color_hex(0x121117),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(btn_display,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直
    lv_obj_set_style_shadow_width(btn_display,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(btn_display, lv_color_hex(0x2b2a30), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn_display,1,LV_PART_MAIN);
    lv_obj_align(btn_display,LV_ALIGN_TOP_LEFT,25,60);
    lv_obj_t * label_master = lv_label_create(btn_display);
    lv_obj_set_style_text_font(label_master,&lv_font_montserrat_12,0);
    lv_label_set_text(label_master," Display ");
    lv_obj_add_event_cb(btn_display,btn_display_event_cb2,LV_EVENT_CLICKED,NULL);

    //2.3.3 创建 settings按钮 从主菜单进入设置启动界面
    lv_obj_t * btn_settings = lv_btn_create(scr_master);
    lv_obj_set_style_radius(btn_settings,3,LV_PART_MAIN);//设置圆角
    lv_obj_set_style_bg_color(btn_settings,lv_color_hex(0x2b2a30),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(btn_settings,lv_color_hex(0x121117),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(btn_settings,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直
    lv_obj_set_style_shadow_width(btn_settings,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(btn_settings, lv_color_hex(0x2b2a30), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn_settings,1,LV_PART_MAIN);
    lv_obj_align(btn_settings,LV_ALIGN_TOP_LEFT,25,110);
    lv_obj_t * label_settings = lv_label_create(btn_settings);
    lv_obj_set_style_text_font(label_settings,&lv_font_montserrat_12,0);
    lv_label_set_text(label_settings,"Settings");
    lv_obj_add_event_cb(btn_settings,btn_settings_event_cb2,LV_EVENT_CLICKED,NULL);

    //2.3.3.1 创建 系统 状态切换按钮
    lv_obj_t * btn_Sys = lv_btn_create(scr_master);
    lv_obj_set_style_radius(btn_Sys,8,LV_PART_MAIN);//设置圆角
    lv_obj_set_style_bg_color(btn_Sys,lv_color_hex(0x3B82F6),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(btn_Sys,lv_color_hex(0x001725),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(btn_Sys,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直渐变
    lv_obj_set_style_shadow_width(btn_Sys,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(btn_Sys, lv_color_hex(0x001725), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn_Sys,1,LV_PART_MAIN);
    lv_obj_align(btn_Sys,LV_ALIGN_TOP_LEFT,260,17);
    lv_obj_t * label_Sys = lv_label_create(btn_Sys);
    lv_obj_set_style_text_font(label_Sys,&lv_font_montserrat_12,0);
    lv_label_set_text(label_Sys,"Sys ");
    lv_obj_add_event_cb(btn_Sys,btn_Sys_event_cb2,LV_EVENT_CLICKED,NULL);

    btn_Fan = lv_btn_create(scr_master);
    lv_obj_set_style_radius(btn_Fan,8,LV_PART_MAIN);//设置圆角
    lv_obj_set_style_bg_color(btn_Fan,lv_color_hex(0x3B82F6),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(btn_Fan,lv_color_hex(0x001725),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(btn_Fan,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直渐变
    lv_obj_set_style_shadow_width(btn_Fan,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(btn_Fan, lv_color_hex(0x001725), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn_Fan,1,LV_PART_MAIN);
    lv_obj_align(btn_Fan,LV_ALIGN_TOP_LEFT,260,67);
    lv_obj_t * label_Fan = lv_label_create(btn_Fan);
    lv_obj_set_style_text_font(label_Fan,&lv_font_montserrat_12,0);
    lv_label_set_text(label_Fan,"Fan");
    lv_obj_add_event_cb(btn_Fan,btn_Fan_event_cb2,LV_EVENT_CLICKED,NULL);

    btn_PV = lv_btn_create(scr_master);
    lv_obj_set_style_radius(btn_PV,8,LV_PART_MAIN);//设置圆角
    lv_obj_set_style_bg_color(btn_PV,lv_color_hex(0x3B82F6),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(btn_PV,lv_color_hex(0x001725),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(btn_PV,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直渐变
    lv_obj_set_style_shadow_width(btn_PV,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(btn_PV, lv_color_hex(0x001725), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn_PV,1,LV_PART_MAIN);
    lv_obj_align(btn_PV,LV_ALIGN_TOP_LEFT,260,117);
    lv_obj_t * label_PV = lv_label_create(btn_PV);
    lv_obj_set_style_text_font(label_PV,&lv_font_montserrat_12,0);
    lv_label_set_text(label_PV,"PV ");
    lv_obj_add_event_cb(btn_PV,btn_PV_event_cb2,LV_EVENT_CLICKED,NULL);

    btn_INV = lv_btn_create(scr_master);
    lv_obj_set_style_radius(btn_INV,8,LV_PART_MAIN);//设置圆角
    lv_obj_set_style_bg_color(btn_INV,lv_color_hex(0x3B82F6),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(btn_INV,lv_color_hex(0x001725),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(btn_INV,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直渐变
    lv_obj_set_style_shadow_width(btn_INV,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(btn_INV, lv_color_hex(0x001725), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn_INV,1,LV_PART_MAIN);
    lv_obj_align(btn_INV,LV_ALIGN_TOP_LEFT,260,167);
    lv_obj_t * label_INV = lv_label_create(btn_INV);
    lv_obj_set_style_text_font(label_INV,&lv_font_montserrat_12,0);
    lv_label_set_text(label_INV,"Inv ");
    lv_obj_add_event_cb(btn_INV,btn_INV_event_cb2,LV_EVENT_CLICKED,NULL);


    //2.3.4 创建 FFT按钮 从示波器界面进入FFT 分析仪
    lv_obj_t *btn_FFT = lv_btn_create(scr_display);
    lv_obj_set_size(btn_FFT,50,38);
    lv_obj_align(btn_FFT,LV_ALIGN_TOP_RIGHT,-3,123);
    lv_obj_set_style_bg_color(btn_FFT,lv_color_hex(0x001927),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(btn_FFT,lv_color_hex(0x01293f),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(btn_FFT,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直
    lv_obj_set_style_shadow_width(btn_FFT,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(btn_FFT, lv_color_hex(0x4678A5), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn_FFT,1,LV_PART_MAIN);
    lv_obj_t * label_FFT = lv_label_create(btn_FFT);
    lv_label_set_text(label_FFT,"FFT");
    lv_obj_center(label_FFT);
    lv_obj_add_event_cb(btn_FFT,btn_FFT_event_cb2,LV_EVENT_CLICKED,NULL);

    //2.3.5 创建右移动按钮
    lv_obj_t * btn_right = lv_btn_create(scr_FFT);
    lv_obj_set_size(btn_right,50,38);
    lv_obj_align(btn_right,LV_ALIGN_TOP_RIGHT,-3,44);
    lv_obj_set_style_bg_color(btn_right,lv_color_hex(0x001927),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(btn_right,lv_color_hex(0x01293f),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(btn_right,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直
    lv_obj_set_style_shadow_width(btn_right,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(btn_right, lv_color_hex(0x4678A5), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn_right,1,LV_PART_MAIN);

    lv_obj_add_event_cb(btn_right, scroll_right_cb2, LV_EVENT_CLICKED, NULL);

    lv_obj_t * label_right = lv_label_create(btn_right);
    lv_label_set_text(label_right, "right");
    lv_obj_center(label_right);
    //2.3.6 创建左移动按钮
    lv_obj_t * btn_left = lv_btn_create(scr_FFT);
    lv_obj_set_size(btn_left,50,38);
    lv_obj_align(btn_left,LV_ALIGN_TOP_RIGHT,-3,86);
    lv_obj_set_style_bg_color(btn_left,lv_color_hex(0x001927),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(btn_left,lv_color_hex(0x01293f),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(btn_left,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直
    lv_obj_set_style_shadow_width(btn_left,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(btn_left, lv_color_hex(0x4678A5), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn_left,1,LV_PART_MAIN);

    lv_obj_add_event_cb(btn_left, scroll_left_cb2, LV_EVENT_CLICKED, NULL);

    lv_obj_t * label_left = lv_label_create(btn_left);
    lv_label_set_text(label_left, "left");
    lv_obj_center(label_left);

    //2.3.7 创建模式切换按钮
    lv_obj_t *btn_mode = lv_btn_create(scr_display);
    lv_obj_set_size(btn_mode,50,38);
    lv_obj_align(btn_mode,LV_ALIGN_TOP_RIGHT,-3,163);
    lv_obj_set_style_bg_color(btn_mode,lv_color_hex(0x001927),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(btn_mode,lv_color_hex(0x01293f),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(btn_mode,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直
    lv_obj_set_style_shadow_width(btn_mode,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(btn_mode, lv_color_hex(0x4678A5), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn_mode,1,LV_PART_MAIN);
    lv_obj_t * label_mode = lv_label_create(btn_mode);
    lv_label_set_text(label_mode,"Mode");
    lv_obj_center(label_mode);
    lv_obj_add_event_cb(btn_mode,btn_mode_event_cb2,LV_EVENT_CLICKED,NULL);

    //离网启动按钮
    lv_obj_t * btn_liwang = lv_btn_create(scr_settings);
    lv_obj_set_style_radius(btn_liwang,8,LV_PART_MAIN);//设置圆角
    lv_obj_set_style_bg_color(btn_liwang,lv_color_hex(0x001623),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(btn_liwang,lv_color_hex(0x002c56),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(btn_liwang,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直渐变
    lv_obj_set_style_shadow_width(btn_liwang,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(btn_liwang, lv_color_hex(0x4f85af), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn_liwang,1,LV_PART_MAIN);
    lv_obj_align(btn_liwang,LV_ALIGN_TOP_LEFT,20,50);
    label_liwang = lv_label_create(btn_liwang);
    lv_obj_set_style_text_font(label_liwang,&noto_sans_sc_16,0);
    lv_label_set_text(label_liwang," 并网 ");
    lv_obj_set_style_text_color(label_liwang, lv_color_hex(0x90EE90), LV_PART_MAIN);
    lv_obj_add_event_cb(btn_liwang,btn_liwang_event_cb2,LV_EVENT_CLICKED,NULL);

    btn_auto = lv_btn_create(scr_settings);
    lv_obj_set_style_radius(btn_auto,8,LV_PART_MAIN);//设置圆角
    lv_obj_set_style_bg_color(btn_auto,lv_color_hex(0x001623),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(btn_auto,lv_color_hex(0x002c56),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(btn_auto,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直渐变
    lv_obj_set_style_shadow_width(btn_auto,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(btn_auto, lv_color_hex(0x4f85af), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn_auto,1,LV_PART_MAIN);
    lv_obj_align(btn_auto,LV_ALIGN_TOP_LEFT,20,110);
    label_auto = lv_label_create(btn_auto);
    lv_obj_set_style_text_font(label_auto,&noto_sans_sc_16,0);
    lv_label_set_text(label_auto," 指定功率分配 ");
        lv_obj_set_style_text_color(label_auto, lv_color_hex(0xFFF8B0), LV_PART_MAIN);  // 黄色
    lv_obj_add_event_cb(btn_auto,btn_auto_event_cb2,LV_EVENT_CLICKED,NULL);

    btn_output = lv_btn_create(scr_settings);
    lv_obj_set_style_radius(btn_output,8,LV_PART_MAIN);//设置圆角
    lv_obj_set_style_bg_color(btn_output,lv_color_hex(0x001623),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(btn_output,lv_color_hex(0x002c56),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(btn_output,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直渐变
    lv_obj_set_style_shadow_width(btn_output,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(btn_output, lv_color_hex(0x4f85af), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn_output,1,LV_PART_MAIN);
    lv_obj_align(btn_output,LV_ALIGN_TOP_LEFT,20,170);
    label_output = lv_label_create(btn_output);
    lv_obj_set_style_text_font(label_output,&noto_sans_sc_16,0);
    lv_label_set_text(label_output," 输出 ");
    lv_obj_set_style_text_color(label_output, lv_color_hex(0xFFFACD), LV_PART_MAIN);
    lv_obj_add_event_cb(btn_output,btn_output_event_cb2,LV_EVENT_CLICKED,NULL);

    btn_reduce = lv_btn_create(scr_settings);
    lv_obj_set_style_radius(btn_reduce,13,LV_PART_MAIN);//设置圆角
    lv_obj_set_style_bg_color(btn_reduce,lv_color_hex(0x3B82F6),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(btn_reduce,lv_color_hex(0x2b2a30),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(btn_reduce,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直渐变
    lv_obj_set_style_shadow_width(btn_reduce,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(btn_reduce, lv_color_hex(0x001725), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn_reduce,1,LV_PART_MAIN);
    lv_obj_align(btn_reduce,LV_ALIGN_TOP_LEFT,120,170);
    lv_obj_t * label_reduce = lv_label_create(btn_reduce);
    lv_obj_set_style_text_font(label_reduce,&lv_font_montserrat_20,0);
    lv_label_set_text(label_reduce,"-");
    lv_obj_set_style_text_color(label_reduce, lv_color_hex(0xFF6666), LV_PART_MAIN);
    lv_obj_add_event_cb(btn_reduce,btn_reduce_event_cb2,LV_EVENT_CLICKED,NULL);
    lv_obj_add_event_cb(btn_reduce,btn_reduce_event_cb2,LV_EVENT_LONG_PRESSED_REPEAT,NULL);

    btn_add = lv_btn_create(scr_settings);
    lv_obj_set_style_radius(btn_add,13,LV_PART_MAIN);//设置圆角
    lv_obj_set_style_bg_color(btn_add,lv_color_hex(0x3B82F6),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(btn_add,lv_color_hex(0x2b2a30),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(btn_add,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直渐变
    lv_obj_set_style_shadow_width(btn_add,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(btn_add, lv_color_hex(0x001725), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn_add,1,LV_PART_MAIN);
    lv_obj_align(btn_add,LV_ALIGN_TOP_LEFT,200,170);
    lv_obj_t * label_add = lv_label_create(btn_add);
    lv_obj_set_style_text_font(label_add,&lv_font_montserrat_20,0);
    lv_label_set_text(label_add,"+");
    lv_obj_set_style_text_color(label_add, lv_color_hex(0xFF6666), LV_PART_MAIN);
    lv_obj_add_event_cb(btn_add,btn_add_event_cb2,LV_EVENT_CLICKED,NULL);
    lv_obj_add_event_cb(btn_add,btn_add_event_cb2,LV_EVENT_LONG_PRESSED_REPEAT,NULL);

    btn_set = lv_btn_create(scr_settings);
    lv_obj_set_style_radius(btn_set,3,LV_PART_MAIN);//设置圆角
    lv_obj_set_style_bg_color(btn_set,lv_color_hex(0x3B82F6),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(btn_set,lv_color_hex(0x2b2a30),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(btn_set,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直渐变
    lv_obj_set_style_shadow_width(btn_set,0,LV_PART_MAIN);
    lv_obj_set_style_border_color(btn_set, lv_color_hex(0x001725), LV_PART_MAIN);
    lv_obj_set_style_border_width(btn_set,1,LV_PART_MAIN);
    lv_obj_align(btn_set,LV_ALIGN_TOP_LEFT,250,170);
    lv_obj_t * label_set = lv_label_create(btn_set);
    lv_obj_set_style_text_font(label_set,&lv_font_montserrat_20,0);
    lv_label_set_text(label_set,"SET");
    lv_obj_set_style_text_color(label_set, lv_color_hex(0xFF6666), LV_PART_MAIN);
    lv_obj_add_event_cb(btn_set,btn_set_event_cb2,LV_EVENT_CLICKED,NULL);


    #pragma endregion

    //2.4创建下拉菜单

    //2.4.1 直接创建drop_down
    dropdown_v_A = lv_dropdown_create(scr_display); // v/div
    lv_obj_t * dropdown_t = lv_dropdown_create(scr_display);// time/div
    lv_obj_t * dropdown_zoom = lv_dropdown_create(scr_display); // 缩放%


    //2.4.2 设置菜单位置 大小
    lv_obj_set_pos(dropdown_v_A,63,3);
    lv_obj_set_size(dropdown_v_A,62,35);

    lv_obj_set_pos(dropdown_t,126,3);
    lv_obj_set_size(dropdown_t,73,35);

    lv_obj_set_pos(dropdown_zoom,200,3);
    lv_obj_set_size(dropdown_zoom,65,35);

    //2.4.2 添加下拉菜单的选项
    lv_dropdown_set_options(dropdown_v_A,"16.5V\n""8V\n""4V\n""2V");
    lv_dropdown_set_options(dropdown_t,"20ms\n""10ms\n""5ms\n""2.5ms");
    lv_dropdown_set_options(dropdown_zoom,"100%\n""150%\n""200%\n""250%");

    //2.4.3 设置菜单颜色
    lv_obj_set_style_border_color(dropdown_v_A, lv_color_hex(0x4678A5), LV_PART_MAIN);//设置边框颜色
    lv_obj_set_style_border_width(dropdown_v_A,1,LV_PART_MAIN);//设置边框宽度
    lv_obj_set_style_border_color(dropdown_t, lv_color_hex(0x4678A5), LV_PART_MAIN);
    lv_obj_set_style_border_width(dropdown_t,1,LV_PART_MAIN);
    lv_obj_set_style_border_color(dropdown_zoom, lv_color_hex(0x4678A5), LV_PART_MAIN);
    lv_obj_set_style_border_width(dropdown_zoom,1,LV_PART_MAIN);

    lv_obj_set_style_bg_color(dropdown_v_A,lv_color_hex(0x001927),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(dropdown_v_A,lv_color_hex(0x01293f),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(dropdown_v_A,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直渐变

    lv_obj_set_style_bg_color(dropdown_t,lv_color_hex(0x001927),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(dropdown_t,lv_color_hex(0x01293f),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(dropdown_t,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直渐变

    lv_obj_set_style_bg_color(dropdown_zoom,lv_color_hex(0x001927),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(dropdown_zoom,lv_color_hex(0x01293f),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(dropdown_zoom,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直渐变

    lv_obj_set_style_text_color(dropdown_v_A, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_style_text_color(dropdown_t, lv_color_hex(0xfbfefc), LV_PART_MAIN);
    lv_obj_set_style_text_color(dropdown_zoom, lv_color_hex(0xfbfefc), LV_PART_MAIN);

    /* 时间下拉框 */
    lv_obj_t * list_t = lv_dropdown_get_list(dropdown_t);
    lv_obj_set_style_bg_color(list_t,lv_color_hex(0x1E3246),LV_PART_MAIN);
    lv_obj_set_style_border_color(list_t, lv_color_hex(0x4678A5), LV_PART_MAIN);
    lv_obj_set_style_border_width(list_t,1,LV_PART_MAIN);
    lv_obj_set_style_text_color(list_t, lv_color_hex(0xfbfefc), LV_PART_MAIN);

    /* 缩放下拉框 */
    lv_obj_t * list_zoom = lv_dropdown_get_list(dropdown_zoom);
    lv_obj_set_style_bg_color(list_zoom,lv_color_hex(0x1E3246),LV_PART_MAIN);
    lv_obj_set_style_border_color(list_zoom, lv_color_hex(0x4678A5), LV_PART_MAIN);
    lv_obj_set_style_border_width(list_zoom,1,LV_PART_MAIN);
    lv_obj_set_style_text_color(list_zoom, lv_color_hex(0xfbfefc), LV_PART_MAIN);

    /* 电压下拉框 */
    lv_obj_t * list_v = lv_dropdown_get_list(dropdown_v_A);
    lv_obj_set_style_bg_color(list_v,lv_color_hex(0x1E3246),LV_PART_MAIN);
    lv_obj_set_style_border_color(list_v, lv_color_hex(0x4678A5), LV_PART_MAIN);
    lv_obj_set_style_border_width(list_v,1,LV_PART_MAIN);
    lv_obj_set_style_text_color(list_v, lv_color_hex(0xfbfefc), LV_PART_MAIN);

    //2.4.4 添加不同选项的回调函数
    lv_obj_add_event_cb(dropdown_v_A,dropdown_v_cb,LV_EVENT_VALUE_CHANGED,NULL);
    // lv_obj_add_event_cb(dropdown_v_A,dropdown_A_cb,LV_EVENT_VALUE_CHANGED,NULL);
    lv_obj_add_event_cb(dropdown_t,dropdown_t_cb,LV_EVENT_VALUE_CHANGED,NULL);
    lv_obj_add_event_cb(dropdown_zoom,dropdown_zoom_cb,LV_EVENT_VALUE_CHANGED,NULL);

    //3.设置vine图表的样式和类型
    lv_obj_set_size(chart,260,200);  //设置大小
    lv_obj_set_pos(chart,0,0);//居中对齐
    lv_chart_set_type(chart,LV_CHART_TYPE_LINE);  //排线格式

    //3.1 修改Y轴的参数
    lv_chart_set_axis_range(chart,LV_CHART_AXIS_PRIMARY_Y,-4096,4096);


    //3.2 设置点的个数
    lv_chart_set_point_count(chart,160);

    //3.3 以移动的方式进行数据刷新
    // lv_chart_set_update_mode(chart,LV_CHART_UPDATE_MODE_CIRCULAR);//循环方式添加新数据
    lv_chart_set_update_mode(chart,LV_CHART_UPDATE_MODE_SHIFT);// 将旧数据向左移动，并将新数据添加到右侧

    //3.4 设置线宽
    lv_obj_set_style_line_width(chart,1,LV_PART_ITEMS);

    //3.5 设置点(光标)大小
    lv_obj_set_style_height(chart,1,LV_PART_INDICATOR);
    lv_obj_set_style_width(chart,1,LV_PART_INDICATOR);


    //3.7 设置网格格数
    lv_chart_set_div_line_count(chart, 9, 9);

    //4. 创建系列
    series1 = lv_chart_add_series(chart,lv_color_hex(0x9dfaf6),LV_CHART_AXIS_PRIMARY_Y);

    //4.1 局内定时器设定
     timer1 = lv_timer_create(add_scr_data,200,chart);
     timer2 = lv_timer_create(add_fft_data,2000,chart_fft);
//     timer3 = lv_timer_create(add_ADC_data,1,NULL);

    // 4.2 如果后续需要修改数据 => 刷新图表

    //5. 创建FFT图表
    //5.1 创建FFT图表的父容器 方便可以滑动查看
    fft_background = lv_obj_create(scr_FFT);
    lv_obj_set_size(fft_background,260,190);
    lv_obj_align(fft_background,LV_ALIGN_TOP_LEFT,3,45);
    lv_obj_set_style_pad_all(fft_background, 0, LV_PART_MAIN); //内边距
    lv_obj_set_style_radius(fft_background, 0, LV_PART_MAIN);  //边角弧度
    lv_obj_set_style_border_width(fft_background,0,LV_PART_MAIN); //轮廓线
    lv_obj_set_scrollbar_mode(fft_background, LV_SCROLLBAR_MODE_OFF);//隐藏滚动条

    //颜色
    lv_obj_set_style_bg_color(fft_background,lv_palette_main(LV_PALETTE_BLUE_GREY),LV_PART_MAIN);

    //5.2 创建父容器的第一个子容器提供水平扩容滑动区域
    lv_obj_t * wrapper = lv_obj_create(fft_background);
    lv_obj_remove_style_all(wrapper);
    lv_obj_set_size(wrapper, lv_pct(200), lv_pct(100));

    //5.3 创建fft条形图图表
    chart_fft = lv_chart_create(wrapper);
    lv_obj_set_width(chart_fft,lv_pct(100));
    lv_obj_set_height(chart_fft,160);
    lv_obj_set_pos(chart_fft,25,6);

    lv_obj_set_style_bg_color(chart_fft,lv_palette_main(LV_PALETTE_BLUE_GREY),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(chart_fft,lv_color_hex(0x01293f),LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(chart_fft,LV_GRAD_DIR_VER,LV_PART_MAIN); // 垂直渐变
    //5.3.1 修改内边距和弧度
    lv_obj_set_style_pad_all(chart_fft, 0, LV_PART_MAIN); //内边距
    lv_obj_set_style_radius(chart_fft, 0, LV_PART_MAIN);  //边角弧度
    lv_obj_set_style_border_width(chart_fft,0,LV_PART_MAIN); //轮廓线
    lv_chart_set_div_line_count(chart_fft, 0, 0);// 设置网格格数

    lv_chart_set_type(chart_fft, LV_CHART_TYPE_BAR);//设置条形图
    lv_chart_set_point_count(chart_fft, 26);
    lv_chart_set_axis_range(chart_fft,LV_CHART_AXIS_PRIMARY_Y,0,100);
    // lv_chart_set_axis_range(chart_fft, LV_CHART_AXIS_PRIMARY_X, 0, 26);
    //5.3.2 柱状样式
    series2 = lv_chart_add_series(chart_fft,lv_color_hex(0x9dfaf6),LV_CHART_AXIS_PRIMARY_Y);

    //5.3.3 设置Y轴刻度
    lv_obj_t * scale_percent = lv_scale_create(wrapper);
    lv_obj_set_pos(scale_percent,2,6);
    lv_obj_set_size(scale_percent,25,160);
    lv_scale_set_mode(scale_percent,LV_SCALE_MODE_VERTICAL_LEFT);
    lv_scale_set_total_tick_count(scale_percent,6);
    lv_scale_set_major_tick_every(scale_percent,1);
    static const char * percent[] = {"0%","20","40","60","80","100",NULL};
    lv_scale_set_text_src(scale_percent, percent);

    //5.3.4 设置X轴刻度
    lv_obj_t * scale_pref = lv_scale_create(wrapper);
    lv_obj_set_pos(scale_pref,31,165);
    lv_obj_set_size(scale_pref ,509,24);
    lv_scale_set_mode(scale_pref,LV_SCALE_MODE_HORIZONTAL_BOTTOM);
    lv_scale_set_total_tick_count(scale_pref,26);
    lv_scale_set_major_tick_every(scale_pref,1);
    static const char * pref[] = {"0","1","2","3","4","5",
        "6","7","8","9","10","11","12","13","14",
        "15","16","17","18","19","20",
        "21","22","23","24","25",NULL};
    lv_scale_set_text_src(scale_pref, pref);
    //5.3.5 设置数据标签
    lv_obj_t * label_THD = lv_label_create(scr_FFT);
    lv_label_set_text(label_THD, "THD:");
    lv_obj_set_pos(label_THD,8,12);
    lv_obj_set_style_text_font(label_THD, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(label_THD,lv_color_hex(0xfbfefc), LV_PART_MAIN);

    label_THD_value = lv_label_create(scr_FFT);
    lv_label_set_text_fmt(label_THD_value, "%.2%%",0);  // 初始值
    lv_obj_set_pos(label_THD_value, 60, 12);  //  "THD:" 后 赋值
    lv_obj_set_style_text_font(label_THD_value, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(label_THD_value, lv_color_hex(0xfbfefc), LV_PART_MAIN);

    lv_chart_set_series_ext_y_array(chart_fft,series2,chart_data);
    lv_chart_refresh(chart_fft);
				
		//初始化隐藏
		//主菜单界面的 开启设备 内容
    lv_obj_add_flag(btn_Fan, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(btn_PV, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(btn_INV, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(chinese_Fan, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(chinese_PV, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(chinese_INV, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(label_Fan_state, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(label_PV_state, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(label_INV_state, LV_OBJ_FLAG_HIDDEN);		

}
