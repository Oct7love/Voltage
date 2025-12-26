#ifndef __EBTN_APP_H
#define __EBTN_APP_H

#include "mydefine.h"

void my_system_init() ;
void ebtn_task(void);
uint8_t get_sampling_state_from_key(void); //获取按键控制的采样状态
uint32_t get_sample_cycle_from_key(void); //获取按键设置的采样周期
void save_sample_cycle_to_flash(uint32_t cycle); //保存采样周期到Flash
uint32_t load_sample_cycle_from_flash(void); //从Flash加载采样周期
void reset_sample_cycle_to_default(void); //重置采样周期为默认值5秒




#endif
