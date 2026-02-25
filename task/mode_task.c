#include "mode_task.h"
#include "send_current_task.h"
#include "chassis_task.h"
#include "cmsis_os.h"
#include "remote_control.h"
#include "gimbal_task.h"
#include "vision.h"
#include "shoot_task.h"
#include "trigger_task.h"
#include "detect.h"
mode_t mode;
/*----------------------------控制模式切换--------------------------*/

/**
 * @brief 主控模式切换
 * @note  滚轮上切换为键鼠控制，滚轮下切换为遥控器控制
 * @param
 */
void Sys_state_change()
{

	mode_init();
	vTaskDelay(10);
	for (;;)
	{

		chassis_speed();
		system_conctrl();
		
		switch (mode.controls_state)
		{
		case RC_CTRL:
			chassis_rc_ctrl();
			shoot_rc_ctrl();
			gimbal_rc_ctrl();
			tirgger_rc_ctrl();
			vision_rc_ctrl();
			break;
		case KEY_CTRL:
			chassis_pc_ctrl();
			gimbal_pc_ctrl();
			shoot_pc_ctrl();
			tirgger_pc_ctrl();
			vision_pc_ctrl();
			break;
		default:
		
			break;
		}

		vTaskDelay(1);
	}
	/* USER CODE END Sys_state_change */
}

// void vision_reset()

/**
 * @brief 控制模式初始化
 * @note
 * @param
 */
void mode_init()
{
	mode.controls_state = RC_CTRL;
	mode.chassis_state = CHASSIS_IDLE;
	mode.shoot_state = SHOOT_IDLE;
	mode.trigger_state = TRIGGER_IDLE;
	mode.gimbal_state = GIMBAL_IDLE;
	mode.chassis_speed_state = SPEED_NORMAL;
	mode.vision_switch_state = VISION_CLOSE;
	toe_offline[0].communication_state = COMMUNICATION_NONE;
}

/**
 * @brief 控制模式切换
 * @note
 * @param
 */
void system_conctrl()
{
	if (rc_ctrl.rc.wheel >= 600)
		mode.controls_state = RC_CTRL;
	else if (rc_ctrl.rc.wheel <= -600)
		mode.controls_state = KEY_CTRL;
	if (mode.gimbal_state == GIMBAL_IDLE)
		mode.chassis_state = CHASSIS_IDLE;
	switch (mode.controls_state)
	{
	case RC_CTRL:
		if (rc_ctrl.rc.wheel <= -600)
		{
			mode.controls_state = KEY_CTRL;
			mode.chassis_state = CHASSIS_IDLE;
			mode.shoot_state = SHOOT_IDLE;
			mode.trigger_state = TRIGGER_IDLE;
			mode.gimbal_state = GIMBAL_IDLE;
			mode.chassis_speed_state = SPEED_NORMAL;
			mode.vision_switch_state = VISION_CLOSE;
		}
		break;
	case KEY_CTRL:
		if (rc_ctrl.rc.wheel >= 600)
		{
			mode.controls_state = RC_CTRL;
			mode.chassis_state = CHASSIS_IDLE;
			mode.shoot_state = SHOOT_IDLE;
			mode.trigger_state = TRIGGER_IDLE;
			mode.gimbal_state = GIMBAL_IDLE;
			mode.chassis_speed_state = SPEED_NORMAL;
			mode.vision_switch_state = VISION_CLOSE;
		}
		break;
	default:
		break;
	}
}

/**
 * @brief 底盘模式切换
 * @note  优化陀螺模式下掉头切换跟随
 * @param
 */
void chassis_mode_change()
{

	if (CHASSIS.last_mode == CHASSIS_TOP && mode.chassis_state == CHASSIS_FOLLOW)
	{
		if (CHASSIS.Rotate_direction == 1)
		{
			if (CHASSIS.diff_angle < -0.6f || CHASSIS.diff_angle > 0.0f)
				mode.chassis_state = CHASSIS_TOP;
			else
			{
				mode.chassis_state = CHASSIS_FOLLOW;
				CHASSIS.Rotate_direction = CHASSIS.Rotate_direction * (-1);
			}
		}
		else if (CHASSIS.Rotate_direction == -1)
		{
			if (CHASSIS.diff_angle > 0.6f || CHASSIS.diff_angle < 0.0f)
				mode.chassis_state = CHASSIS_TOP;
			else
			{
				mode.chassis_state = CHASSIS_FOLLOW;
				CHASSIS.Rotate_direction = CHASSIS.Rotate_direction * (-1);
			}
		}
	}
	CHASSIS.last_mode = mode.chassis_state;
}

/**
 * @brief 遥控器控制底盘
 * @note
 * @param
 */
void chassis_rc_ctrl()
{
	if (toe_offline[0].communication_state == COMMUNICATION_NONE || rc_ctrl.rc.s[0] == 2)
		mode.chassis_state = CHASSIS_IDLE; // 无力
	if (mode.gimbal_state != GIMBAL_IDLE)
	{
		switch (rc_ctrl.rc.s[0])
		{
		case 1: // 陀螺
			mode.chassis_state = CHASSIS_TOP;
			break;
		case 3: // 跟随
			mode.chassis_state = CHASSIS_FOLLOW;
			break;
		case 2:
			mode.chassis_state = CHASSIS_IDLE; // 无力
			break;
		default:
			mode.chassis_state = CHASSIS_IDLE; // 无力
			break;
		}
	}
	else
		mode.chassis_state = CHASSIS_IDLE; // 无力

	chassis_mode_change();
}

/**
 * @brief 遥控器控制云台
 * @note
 * @param
 */

void gimbal_rc_ctrl()
{
	//	if(gimbal_mode==GIMBAL_NORMAL)
	//		GIMBAL.weak_flag=0;

	if (toe_offline[0].communication_state == COMMUNICATION_NONE)
		mode.gimbal_state = GIMBAL_IDLE;
	else
	{
		if (rc_ctrl.rc.s[1] != 1)
		{
			mode.gimbal_state = GIMBAL_NORMAL;
		}
		else
			mode.gimbal_state = GIMBAL_VISION;
		if (GIMBAL.last_mode == GIMBAL_IDLE && mode.gimbal_state != GIMBAL_IDLE)
		{
			GIMBAL.PT_flag = 1;
		}
	}

	GIMBAL.last_mode = mode.gimbal_state;
}

/**
 * @brief 遥控器控制视觉
 * @note
 * @param
 */
void vision_rc_ctrl()
{
	if (toe_offline[0].communication_state == COMMUNICATION_NONE)
	{
		mode.vision_switch_state = VISION_CLOSE;
	}
	else
	{
		if (rc_ctrl.rc.s[0] == 3)
			mode.vision_switch_state = VISION_SMALL_BUFF;
		else if (rc_ctrl.rc.s[0] == 1)
			mode.vision_switch_state = VISION_BIG_BUFF;
		else if (rc_ctrl.rc.s[0] == 2)
			mode.vision_switch_state = VISION_ARMOR;
	}
}

/**
 * @brief 遥控器控制摩擦轮
 * @note
 * @param
 */
void shoot_rc_ctrl()
{
	if (rc_ctrl.rc.s[1] == 2 || toe_offline[0].communication_state == COMMUNICATION_NONE)
		mode.shoot_state=SHOOT_IDLE;
	else
		mode.shoot_state=SHOOT_OPEN;
}

/**
 * @brief 遥控器控制拨盘
 * @note
 * @param
 */
void tirgger_rc_ctrl()
{
	if (toe_offline[0].communication_state == COMMUNICATION_NORMAL)
	{
		if (mode.gimbal_state == GIMBAL_NORMAL) // 修改
		{
			if (TRIGGER.weak_flag == 0 && rc_ctrl.rc.s[1] != 2) // 未超热量
			{
				if (rc_ctrl.rc.WHEEL_State == DOWN_SHORT)
					mode.trigger_state = TRIGGER_SINGLE;
				else if (rc_ctrl.rc.WHEEL_State == DOWN_LONG)
					mode.trigger_state = TRIGGER_LONG;
				else
					mode.trigger_state = TRIGGER_IDLE;
			}
			else
				mode.trigger_state = TRIGGER_IDLE;
		} // 修改

		if (mode.gimbal_state == GIMBAL_VISION)
		{
			if (VisionToGimbal.mode == 0)
			{
				mode.trigger_state = TRIGGER_IDLE;
			}
			if (VisionToGimbal.mode == 1)
			{
				mode.trigger_state = TRIGGER_IDLE;
			}
			if (VisionToGimbal.mode == 2)
			{
				if (TRIGGER.weak_flag == 0) //
				{							//
					if (mode.vision_switch_state == VISION_ARMOR)
						mode.trigger_state = TRIGGER_LONG;
					
					if (mode.vision_switch_state == VISION_SMALL_BUFF || mode.vision_switch_state == VISION_BIG_BUFF)
						mode.trigger_state = TRIGGER_SINGLE;
				} //
				else						  //
					mode.trigger_state = TRIGGER_IDLE; //
			}
		}
	}
	else
		mode.trigger_state = TRIGGER_IDLE;
}


/**
 * @brief 键盘控制底盘
 * @note
 * @param
 */
void chassis_pc_ctrl()
{
	if (toe_offline[0].communication_state == COMMUNICATION_NONE)
	{
		mode.chassis_state = CHASSIS_IDLE;
	}
	else
	{
		if (mode.gimbal_state != GIMBAL_IDLE)
		{
			if (GIMBAL.Follow_stop)
			{
				if (rc_ctrl.keyboard.key_CTRL == 1)
					mode.chassis_state = CHASSIS_TOP;
				else
					mode.chassis_state = CHASSIS_IDLE;
			}
			else
			{
				if (rc_ctrl.keyboard.key_CTRL == 1)
					mode.chassis_state = CHASSIS_TOP;
				else
					mode.chassis_state = CHASSIS_FOLLOW;
			}
		}
		else
			mode.chassis_state = CHASSIS_IDLE;
	}

	chassis_mode_change();
}

/**
 * @brief 键盘控制云台
 * @note
 * @param
 */
void gimbal_pc_ctrl()
{
	//	if(gimbal_mode==GIMBAL_NORMAL)
	//		GIMBAL.weak_flag=0;
	if (toe_offline[0].communication_state == COMMUNICATION_NONE)
		mode.gimbal_state = GIMBAL_IDLE;
	else
	{
		if (rc_ctrl.mouse.press_r == 0)
		{
			if (rc_ctrl.keyboard.flag_X == 1)
				mode.gimbal_state = GIMBAL_NORMAL;
			else
				mode.gimbal_state = GIMBAL_IDLE;
		}
		else if (GIMBAL.IF_DT_OVER == 1)
			mode.gimbal_state = GIMBAL_VISION;
	}

	if (rc_ctrl.keyboard.key_B == 1)
		GIMBAL.PT_flag = 1;
	else
		GIMBAL.PT_flag = 0;

	if (rc_ctrl.keyboard.key_R == 1 && GIMBAL.IF_DT_OVER == 1 && mode.gimbal_state == GIMBAL_NORMAL) // 调头——键鼠
	{
		GIMBAL.DT_Time++;
	}
	if (GIMBAL.DT_Time > 0 && rc_ctrl.keyboard.key_R == 0)
	{
		GIMBAL.DT_Time = 0;

		GIMBAL.IF_DT = 1;
		GIMBAL.IF_DT_OVER = 0;
	}


	GIMBAL.last_mode = mode.gimbal_state;
}

/**
 * @brief 键鼠控制视觉
 * @note
 * @param
 */
void vision_pc_ctrl()
{
	if (toe_offline[0].communication_state == COMMUNICATION_NONE)
	{
		mode.vision_switch_state = VISION_CLOSE;
	}
	else
	{
		if (mode.gimbal_state == GIMBAL_VISION)
		{
			if (rc_ctrl.mouse.press_l == 1)
				mode.vision_switch_state = VISION_ARMOR;
			else if (rc_ctrl.keyboard.key_V)
				mode.vision_switch_state = VISION_SMALL_BUFF;
			else if (rc_ctrl.keyboard.key_Z)
				mode.vision_switch_state = VISION_BIG_BUFF;
			else
				mode.vision_switch_state = VISION_CLOSE;
		}
	}
}

/**
 * @brief 键鼠控制摩擦轮
 * @note
 * @param
 */
void shoot_pc_ctrl()
{
	if (rc_ctrl.keyboard.flag_C == 1 && toe_offline[0].communication_state == COMMUNICATION_NORMAL)
		mode.shoot_state=SHOOT_OPEN;
	if (toe_offline[0].communication_state == COMMUNICATION_NONE || rc_ctrl.keyboard.flag_C == 0)
		mode.shoot_state=SHOOT_IDLE;
}

/**
 * @brief 键鼠控制拨盘
 * @note
 * @param
 */
void tirgger_pc_ctrl()
{

	if (toe_offline[0].communication_state == COMMUNICATION_NORMAL && mode.shoot_state==SHOOT_OPEN)
	{
		if (mode.gimbal_state == GIMBAL_NORMAL)//&&TRIGGER.back_over_flag
		{
			if (TRIGGER.weak_flag == 0)
			{
				if (rc_ctrl.mouse.KEY_L_State == PUSH_SHORT)
					mode.trigger_state = TRIGGER_SINGLE;
				else if (rc_ctrl.mouse.KEY_L_State == PUSH_LONG)
					mode.trigger_state = TRIGGER_LONG;
				else
					mode.trigger_state =TRIGGER_IDLE;
			}
			else
				mode.trigger_state =TRIGGER_IDLE;
		}
	}
	else
		mode.trigger_state =TRIGGER_IDLE;

	if (mode.gimbal_state == GIMBAL_VISION && mode.shoot_state==SHOOT_OPEN)//&&TRIGGER.back_over_flag
	{
		switch(VisionToGimbal.mode)
			{
				case 0:
					mode.trigger_state =TRIGGER_IDLE;
				break;
				case 1:
					mode.trigger_state =TRIGGER_IDLE;
				break;
				case 2:
				
					if (TRIGGER.weak_flag == 0) 
					{							
						if (mode.vision_switch_state == VISION_ARMOR)
							mode.trigger_state = TRIGGER_LONG;
						if (mode.vision_switch_state == VISION_SMALL_BUFF || mode.vision_switch_state == VISION_BIG_BUFF)
							mode.trigger_state = TRIGGER_SINGLE;
					} 
					else						  
						mode.trigger_state =TRIGGER_IDLE;
								
				break;
				default :
				break;
			}
	}
}

// 底盘加速度
void chassis_speed(void)
{
	if (rc_ctrl.keyboard.key_Shift)
	{
		mode.chassis_speed_state = SPEED_SHIFT;
	}
	else if (rc_ctrl.keyboard.key_E)
	{
		mode.chassis_speed_state = SPEED_FLY;
	}
	else
	{
		mode.chassis_speed_state = SPEED_NORMAL;
	}
}
