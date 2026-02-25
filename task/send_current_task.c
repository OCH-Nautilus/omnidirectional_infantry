/*--------------------头文件声明区域--------------------------*/

#include "send_current_task.h"
#include "bsp_can.h"
#include "remote_control.h"
#include "cmsis_os.h"
#include "CAN_receive.h"
#include "config.h"
#include "shoot_task.h"
#include "gimbal_task.h"
#include "SuperCAP.h"
#include "mode_task.h"
#include "chassis_power.h"
#include "chassis_task.h"
#include "task.h"
#include "trigger_task.h"
/*----------------------------控制层--------------------------*/

/**
 * @brief 总体电流发送
 * @note
 * @param
 */
void Overall_Ctrl()
{
	vTaskDelay(30);
	/* USER CODE BEGIN Overall_Ctrl */
	/* Infinite loop */
	for (;;)
	{
		enable_disable_DM4310();
#ifdef GIMBAL_YAW_SENT
		yaw_ctrl_current();
#else
		Error_Yaw();
#endif
#ifdef GIMBAL_PITCH_SENT
		pitch_ctrl_current();
#else
		Error_Pitch();
#endif
		vTaskDelay(1);

#ifdef SHOOT_SEND
		shoot_ctrl_current();
#else
		Error_Shoot();
#endif
#ifdef RELAY
		Signal_relay();
#endif
#ifdef CAP
		SupPower_Mode_Change();
#endif
	}

	vTaskDelay(1);
}
	/* USER CODE END Overall_Ctrl */

/**
 * @brief 底盘电流发送
 * @note
 * @param
 */

void chassis_ctrl_current()
{
	chassis_power_control_xj();
	
	set_motor_current(&hcan1, 0x200, CHASSIS.output[RL], CHASSIS.output[FR], CHASSIS.output[FL], CHASSIS.output[RR]);

}

/**
 * @brief 云台yaw电流发送
 * @note
 * @param
 */

void yaw_ctrl_current()
{
	if(mode.gimbal_state==GIMBAL_IDLE)
		ctrl_motor(&hcan1, 0x01, 0, 0, 0, 0, 0); //	GIMBAL.output_yaw
	else
		ctrl_motor(&hcan1, 0x01, 0, 0, 0, 0, GIMBAL.output_yaw);
}

/**
 * @brief 云台pitch电流发送
 * @note
 * @param
 */
void pitch_ctrl_current()
{	if(mode.gimbal_state==GIMBAL_IDLE)
		ctrl_motor(&hcan2, 0x01, 0, 0, 0, 0, 0); //-0.5*cos(INS.Pitch/180*3.14f)
	else
		ctrl_motor(&hcan2, 0x01, 0, 0, 0, 0, GIMBAL.output_pitch);
}
/**
 * @brief 摩擦轮拨盘电流发送
 * @note
 * @param
 */
void shoot_ctrl_current()
{
	set_motor_current(&hcan2, 0x1ff, TRIGGER.output, SHOOT.output[0], SHOOT.output[1], 0);
}

/**
 * @brief yaw云台错误电流发送
 * @note
 * @param
 */
void Error_Yaw()
{
	ctrl_motor(&hcan1, 0x01, 0, 0, 0, 0, 0);
}

/**
 * @brief pitch云台错误电流发送
 * @note
 * @param
 */
void Error_Pitch()
{
	ctrl_motor(&hcan2, 0x01, 0, 0, 0, 0, 0);
}

/**
 * @brief 底盘错误电流发送
 * @note
 * @param
 */
void Error_Chassis()
{
	set_motor_current(&hcan1, 0x200, 0, 0, 0, 0);
}
/**
 * @brief 摩擦轮错误电流发送
 * @note
 * @param
 */

void Error_Shoot()
{
	set_motor_current(&hcan2, 0x1ff, 0, 0, 0, 0);
	osDelay(1);
}

/**
 * @brief 继电器
 * @note
 * @param
 */
int dd = 0;
void Signal_relay()
{

	HAL_GPIO_WritePin(GPIOI, GPIO_PIN_7 | GPIO_PIN_6, GPIO_PIN_SET);
	//	if(rc_ctrl.keyboard.flag_G==1)
	//		HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);
	//	else
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_SET);
}


void enable_disable_DM4310(void)
{
	static int16_t dm_cnt=30;
	if (mode.gimbal_state != GIMBAL_IDLE)
	{			
			if (dm_cnt > 0)
			{
					damiao_init(&hcan1, 0x01);
					dm_cnt--;
					vTaskDelay(1);
			}
			
	}
	else
	{
			damiao_exit(&hcan1, 0x01);
			dm_cnt=30;
			vTaskDelay(1);
	}
}
