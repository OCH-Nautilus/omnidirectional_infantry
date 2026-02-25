/*--------------------头文件声明区域--------------------------*/

#include "gimbal_task.h"
#include "cmsis_os.h"
#include "pid.h"
#include "CAN_receive.h"
#include "remote_control.h"
#include "ins_task.h"
#include "bsp_can.h"
#include "send_current_task.h"
#include "config.h"
#include "chassis_task.h"
#include "cmsis_os.h"
#include "vision.h"
#include "mode_task.h"
#include "lowpass.h"
#include "task.h"
#include "kalman.h"
/*---------------------变量声明区域---------------------*/
first_order_filter_type_t pitch_lowpass_key, yaw_lowpass_key;
feedforward_control_t yaw_vision_forward;
feedforward_control_t pitch_vision_forward;
feedforward_control_t yaw_vision_forward_mechanism;
feedforward_control_t pitch_vision_forward_mechanism;
//系统辨识
pid_type_def pid_yaw_angle_Recognition;
pid_type_def pid_yaw_speed_Recognition;
pid_type_def pid_pitch_angle_Recognition;
pid_type_def pid_pitch_speed_Recognition;

// 无视觉
pid_type_def pid_yaw_angle;
pid_type_def pid_yaw_speed;
pid_type_def pid_pitch_angle;
pid_type_def pid_pitch_speed;
// 自瞄装甲板
pid_type_def pid_yaw_vision_armor_angle;
pid_type_def pid_yaw_vision_armor_speed;
pid_type_def pid_armor;
pid_type_def pid_pitch_vision_armor_angle;
pid_type_def pid_pitch_vision_armor_speed;
// 打符
pid_type_def pid_yaw_vision_buff_angle;
pid_type_def pid_yaw_vision_buff_speed;
pid_type_def pid_pitch_vision_buff_angle;
pid_type_def pid_pitch_vision_buff_speed;

Modeling_Parameters_t Modeling_Parameters_yaw;
extKalman_t kalman_vision_yaw;
extKalman_t kalman_vision_pitch;
GIMBAL_t GIMBAL;

float low_pass_yaw_key_num[1] = {LowPass_YAW_KEY_NUM};
float low_pass_pitch_key_num[1] = {LowPass_PITCH_KEY_NUM};
float temp_angle;
float temp_yaw;
float temp_pitch;
extern uint16_t found_flag;

//删除
pid_type_def small_angle;
pid_type_def small_speed;
/**
 * @brief 云台总任务
 * @note
 * @param
 */float out_small=0;
void gimbal_test(void const *argument)
{
	
	gimbal_init();
	vTaskDelay(10);
	for (;;)
	{
		

		if (mode.controls_state == RC_CTRL)
			gimbal_mode_rc_ctrl();
		else if (mode.controls_state == KEY_CTRL)
			gimbal_mode_key_ctrl();

		UBaseType_t highWaterMark = uxTaskGetStackHighWaterMark(NULL); // 剩余堆栈
				gimbal_pid_calc();
		vTaskDelay(1);
	}
	/* USER CODE END StartINSTask */
}

/*---------------------云台任务层----------------------*/
/**
 * @brief 云台初始化
 * @note
 * @param
 */
void gimbal_init()
{
	
	//系统辨识参数
	Modeling_Parameters_yaw.Inertia=0.0618f;
	Modeling_Parameters_yaw.Viscosity_coefficient=0.0954f;//
	Modeling_Parameters_yaw.Gravity=0;
	Modeling_Parameters_yaw.F_Coulomb=0.4253f;//

	GIMBAL.yaw_target = INS.YawTotalAngle;
	GIMBAL.pitch_target = INS.Pitch;
	GIMBAL.last_mode = GIMBAL_IDLE;
	GIMBAL.PT_flag = 0;
	// GIMBAL.weak_flag=0;
	GIMBAL.Follow_stop = 0;

	damiao_exit(&hcan2, 0x01);
	damiao_exit(&hcan1, 0x01);
	first_order_filter_init(&yaw_lowpass_key, LowPass_YAW_KEY_TIME, low_pass_yaw_key_num);
	first_order_filter_init(&pitch_lowpass_key, LowPass_PITCH_KEY_TIME, low_pass_pitch_key_num);

	KalmanCreate(&kalman_vision_pitch,0.3,11);
	KalmanCreate(&kalman_vision_yaw,0.1,11);

	feedforward_control_init(&yaw_vision_forward, VISION_YAW_ALPHA, VISION_YAW_BELTA, VISION_YAW_OUTMAX);
	feedforward_control_init(&pitch_vision_forward, VISION_PITCH_ALPHA, VISION_PITCH_BELTA, VISION_PITCH_OUTMAX);

	feedforward_control_init(&yaw_vision_forward_mechanism, VISION_YAW_ALPHA_MECHANIASM, VISION_YAW_BELTA_MECHANIASM, VISION_YAW_OUTMAX_MECHANIASM);
	feedforward_control_init(&pitch_vision_forward_mechanism, VISION_PITCH_ALPHA_MECHANIASM, VISION_PITCH_BELTA_MECHANIASM, VISION_PITCH_OUTMAX_MECHANIASM);
	//系统辨识
	PID_init(&pid_yaw_angle_Recognition, PID_YAW_ANGLE_RECO_MODE, PID_YAW_ANGLE_RECO_KP, PID_YAW_ANGLE_RECO_KI, PID_YAW_ANGLE_RECO_KD, PID_YAW_ANGLE_RECO_IMAX_OUT, PID_YAW_ANGLE_RECO_MAX_OUT);
	PID_init(&pid_yaw_speed_Recognition, PID_YAW_SPEED_RECO_MODE, PID_YAW_SPEED_RECO_KP, PID_YAW_SPEED_RECO_KI, PID_YAW_SPEED_RECO_KD, PID_YAW_SPEED_RECO_IMAX_OUT, PID_YAW_SPEED_RECO_MAX_OUT);
	PID_init(&pid_pitch_angle_Recognition, PID_PITCH_ANGLE_RECO_MODE, PID_PITCH_ANGLE_RECO_KP, PID_PITCH_ANGLE_RECO_KI, PID_PITCH_ANGLE_RECO_KD, PID_PITCH_ANGLE_RECO_IMAX_OUT, PID_PITCH_ANGLE_RECO_MAX_OUT);
	PID_init(&pid_pitch_speed_Recognition, PID_PITCH_SPEED_RECO_MODE, PID_PITCH_SPEED_RECO_KP, PID_PITCH_SPEED_RECO_KI, PID_PITCH_SPEED_RECO_KD, PID_PITCH_SPEED_RECO_IMAX_OUT, PID_PITCH_SPEED_RECO_MAX_OUT);

	// 无视觉
	PID_init(&pid_yaw_angle, PID_YAW_ANGLE_MODE, PID_YAW_ANGLE_KP, PID_YAW_ANGLE_KI, PID_YAW_ANGLE_KD, PID_YAW_ANGLE_IMAX_OUT, PID_YAW_ANGLE_MAX_OUT);
	PID_init(&pid_yaw_speed, PID_YAW_SPEED_MODE, PID_YAW_SPEED_KP, PID_YAW_SPEED_KI, PID_YAW_SPEED_KD, PID_YAW_SPEED_IMAX_OUT, PID_YAW_SPEED_MAX_OUT);
	PID_init(&pid_pitch_angle, PID_PITCH_ANGLE_MODE, PID_PITCH_ANGLE_KP, PID_PITCH_ANGLE_KI, PID_PITCH_ANGLE_KD, PID_PITCH_ANGLE_IMAX_OUT, PID_PITCH_ANGLE_MAX_OUT);
	PID_init(&pid_pitch_speed, PID_PITCH_SPEED_MODE, PID_PITCH_SPEED_KP, PID_PITCH_SPEED_KI, PID_PITCH_SPEED_KD, PID_PITCH_SPEED_IMAX_OUT, PID_PITCH_SPEED_MAX_OUT);
	// 装甲板
	PID_init(&pid_yaw_vision_armor_angle, PID_YAW_VISION_ARMOR_ANGLE_MODE, PID_YAW_VISION_ARMOR_ANGLE_KP, PID_YAW_VISION_ARMOR_ANGLE_KI, PID_YAW_VISION_ARMOR_ANGLE_KD, PID_YAW_VISION_ARMOR_ANGLE_IMAX_OUT, PID_YAW_VISION_ARMOR_ANGLE_MAX_OUT);
	PID_init(&pid_yaw_vision_armor_speed, PID_YAW_VISION_ARMOR_SPEED_MODE, PID_YAW_VISION_ARMOR_SPEED_KP, PID_YAW_VISION_ARMOR_SPEED_KI, PID_YAW_VISION_ARMOR_SPEED_KD, PID_YAW_VISION_ARMOR_SPEED_IMAX_OUT, PID_YAW_VISION_ARMOR_SPEED_MAX_OUT);
	PID_init(&pid_pitch_vision_armor_angle, PID_PITCH_VISION_ARMOR_ANGLE_MODE, PID_PITCH_VISION_ARMOR_ANGLE_KP, PID_PITCH_VISION_ARMOR_ANGLE_KI, PID_PITCH_VISION_ARMOR_ANGLE_KD, PID_PITCH_VISION_ARMOR_ANGLE_IMAX_OUT, PID_PITCH_VISION_ARMOR_ANGLE_MAX_OUT);
	PID_init(&pid_pitch_vision_armor_speed, PID_PITCH_VISION_ARMOR_SPEED_MODE, PID_PITCH_VISION_ARMOR_SPEED_KP, PID_PITCH_VISION_ARMOR_SPEED_KI, PID_PITCH_VISION_ARMOR_SPEED_KD, PID_PITCH_VISION_ARMOR_SPEED_IMAX_OUT, PID_PITCH_VISION_ARMOR_SPEED_MAX_OUT);
	// buff
	PID_init(&pid_yaw_vision_buff_angle, PID_YAW_VISION_BUFF_ANGLE_MODE, PID_YAW_VISION_BUFF_ANGLE_KP, PID_YAW_VISION_BUFF_ANGLE_KI, PID_YAW_VISION_BUFF_ANGLE_KD, PID_YAW_VISION_BUFF_ANGLE_IMAX_OUT, PID_YAW_VISION_BUFF_ANGLE_MAX_OUT);
	PID_init(&pid_yaw_vision_buff_speed, PID_YAW_VISION_BUFF_SPEED_MODE, PID_YAW_VISION_BUFF_SPEED_KP, PID_YAW_VISION_BUFF_SPEED_KI, PID_YAW_VISION_BUFF_SPEED_KD, PID_YAW_VISION_BUFF_SPEED_IMAX_OUT, PID_YAW_VISION_BUFF_SPEED_MAX_OUT);
	PID_init(&pid_pitch_vision_buff_angle, PID_PITCH_VISION_BUFF_ANGLE_MODE, PID_PITCH_VISION_BUFF_ANGLE_KP, PID_PITCH_VISION_BUFF_ANGLE_KI, PID_PITCH_VISION_BUFF_ANGLE_KD, PID_PITCH_VISION_BUFF_ANGLE_IMAX_OUT, PID_PITCH_VISION_BUFF_ANGLE_MAX_OUT);
	PID_init(&pid_pitch_vision_buff_speed, PID_PITCH_VISION_BUFF_SPEED_MODE, PID_PITCH_VISION_BUFF_SPEED_KP, PID_PITCH_VISION_BUFF_SPEED_KI, PID_PITCH_VISION_BUFF_SPEED_KD, PID_PITCH_VISION_BUFF_SPEED_IMAX_OUT, PID_PITCH_VISION_BUFF_SPEED_MAX_OUT);

//删除
PID_init(&small_angle,0,0.2,0,0,0,7);
PID_init(&small_speed,0,0.5,0,0,0,3);

}

/**
 * @brief 云台pid计算
 * @note
 * @param
 */
void gimbal_pid_calc()
{
	// 无视觉
	if (mode.gimbal_state == GIMBAL_NORMAL)
	{

		if (mode.controls_state == RC_CTRL)
		{
			PID_calc(&pid_pitch_angle, INS.Pitch, GIMBAL.pitch_target);
			GIMBAL.output_pitch = PID_calc(&pid_pitch_speed, INS.Gyro[1], pid_pitch_angle.out);
			PID_calc(&pid_yaw_angle, INS.YawTotalAngle, GIMBAL.yaw_target);
			GIMBAL.output_yaw = PID_calc(&pid_yaw_speed, INS.Gyro[2], pid_yaw_angle.out); // z轴角速度INS.Gyro[2]
		}
		if (mode.controls_state == KEY_CTRL)
		{

			PID_calc(&pid_pitch_angle, INS.Pitch, GIMBAL.lowpass_pitch_target);
			GIMBAL.output_pitch = PID_calc(&pid_pitch_speed, INS.Gyro[1], pid_pitch_angle.out);
			if (GIMBAL.IF_DT_OVER == 1)
			{
				PID_calc(&pid_yaw_angle, INS.YawTotalAngle, GIMBAL.lowpass_yaw_target);
				GIMBAL.output_yaw = PID_calc(&pid_yaw_speed, INS.Gyro[2], pid_yaw_angle.out); // z轴角速度INS.Gyro[2]
			}
			else
			{
				PID_calc(&pid_yaw_angle, INS.YawTotalAngle, GIMBAL.yaw_target);
				GIMBAL.output_yaw = PID_calc(&pid_yaw_speed, INS.Gyro[2], pid_yaw_angle.out); // z轴角速度INS.Gyro[2]
			}
		}
	}
	// 装甲板
	else if (mode.gimbal_state == GIMBAL_VISION && mode.vision_switch_state == VISION_ARMOR)
	{
		temp_angle = PID_calc(&pid_yaw_vision_armor_angle, INS.YawTotalAngle, GIMBAL.yaw_target); //+ feedforward_control_calc(&yaw_vision_forward,GIMBAL.yaw_target)
		GIMBAL.output_yaw = PID_calc(&pid_yaw_vision_armor_speed, INS.Gyro[2], temp_angle);
		PID_calc(&pid_pitch_vision_armor_angle, INS.Pitch, GIMBAL.pitch_target);
		GIMBAL.output_pitch = PID_calc(&pid_pitch_vision_armor_speed, INS.Gyro[1], pid_pitch_vision_armor_angle.out);
	}

	// buff
	else if (mode.gimbal_state == GIMBAL_VISION && (mode.vision_switch_state == VISION_SMALL_BUFF || mode.vision_switch_state == VISION_BIG_BUFF))
	{

		PID_calc(&pid_yaw_vision_buff_angle, INS.YawTotalAngle, GIMBAL.yaw_target);
		GIMBAL.output_yaw = PID_calc(&pid_yaw_vision_buff_speed, INS.Gyro[2], pid_yaw_vision_buff_angle.out);
		PID_calc(&pid_pitch_vision_buff_angle, INS.Pitch, GIMBAL.pitch_target);
		GIMBAL.output_pitch = PID_calc(&pid_pitch_vision_buff_speed, INS.Gyro[1], pid_pitch_vision_buff_angle.out);
	}
	else
	{
		GIMBAL.output_yaw = 0;
		GIMBAL.output_pitch = 0;
	}
	//	if(gimbal_mode==GIMBAL_VISION&&gimbal_vision_mode==GIMBAL_VISION_IDLE)
	//	{
	//		GIMBAL.output_yaw=PID_calc(&pid_yaw_vision_buff_speed,INS.Gyro[2],0);
	//		GIMBAL.output_pitch=PID_calc(&pid_pitch_vision_buff_speed,INS.Gyro[1],0);
	//	}
}
/**********************************遥控器控制云台***********************************/
/**
 * @brief gimbal_mode_rc_ctrl
 * @note
 * @param
 */
void gimbal_mode_rc_ctrl()
{
	switch (mode.gimbal_state)
	{
	case GIMBAL_IDLE:
		gimbal_mode_rc_idle();
		break;
	case GIMBAL_NORMAL:
		gimbal_mode_rc_normal();
		break;
	case GIMBAL_VISION:
		gimbal_mode_rc_vision();
		break;
	default:
		gimbal_mode_rc_idle();
		break;
	}
}

void gimbal_mode_rc_normal()
{
	GIMBAL.yaw_target -= rc_ctrl.rc.ch[2] * SENSITIVITY_YAW_RC;

	if (GIMBAL.PT_flag == 0)
		GIMBAL.pitch_target -= rc_ctrl.rc.ch[3] * SENSITIVITY_PITCH_RC;
	else
	{
		if (fabs(GIMBAL.pitch_target - INS.Pitch) < 2.0f && fabs(-INS.Pitch) > 8)
		{
			if (INS.Pitch < -5.0f)
			{
				GIMBAL.pitch_target = INS.Pitch + 3.0f;
			}
			else if (INS.Pitch > 5.0f)
			{
				GIMBAL.pitch_target = INS.Pitch - 3.0f;
			}			
		}
		else if (fabs(-INS.Pitch) <= 8)
		{
			GIMBAL.pitch_target = 0.0f;
			GIMBAL.PT_flag = 0;
		}
	}
	GIMBAL.pitch_target = pitch_protect(GIMBAL.pitch_target);
	gimbal_u_turn();

	Modeling_Parameters_yaw.target_vel=	PID_calc(&pid_yaw_angle_Recognition, INS.YawTotalAngle, GIMBAL.yaw_target);
	Modeling_Parameters_yaw.target_acc=PID_calc(&pid_yaw_speed_Recognition, INS.Gyro[2], pid_yaw_angle_Recognition.out);
	//GIMBAL.output_yaw=Modeling_Parameters_cacl(Modeling_Parameters_yaw);
	
	
	PID_calc(&pid_pitch_angle, INS.Pitch, GIMBAL.pitch_target);
	GIMBAL.output_pitch = PID_calc(&pid_pitch_speed, INS.Gyro[1], pid_pitch_angle.out); //-0.4*cos(INS.Pitch/180*3.14f);
		
	PID_calc(&pid_yaw_angle, INS.YawTotalAngle, GIMBAL.yaw_target);
	GIMBAL.output_yaw = PID_calc(&pid_yaw_speed, INS.Gyro[2], pid_yaw_angle.out); // z轴角速度INS.Gyro[2]
	
}
void gimbal_mode_rc_vision()
{
	if (found_flag) // VisionToGimbal.mode!=0
	{
		if (mode.vision_switch_state == VISION_ARMOR)
		{
			GIMBAL.yaw_target = GIMBAL.yaw_vision_target;
			//GIMBAL.yaw_target = KalmanFilter(&kalman_vision_yaw,GIMBAL.yaw_vision_target);//对视觉传的yaw角度进行卡尔曼滤波
			GIMBAL.pitch_target = GIMBAL.pitch_vision_target;
			//GIMBAL.pitch_target = KalmanFilter(&kalman_vision_pitch,GIMBAL.pitch_vision_target);//对视觉传的yaw角度进行卡尔曼滤波
		}
		else if(mode.vision_switch_state==VISION_SMALL_BUFF||mode.vision_switch_state==VISION_BIG_BUFF)
		{
			GIMBAL.yaw_target=GIMBAL.yaw_vision_target;
			GIMBAL.pitch_target=GIMBAL.pitch_vision_target;
		}
	}
	else
	{
		GIMBAL.yaw_target -= rc_ctrl.rc.ch[2] * SENSITIVITY_YAW_RC;
		GIMBAL.pitch_target -= rc_ctrl.rc.ch[3] * SENSITIVITY_PITCH_RC;
	}

	if (mode.vision_switch_state == VISION_ARMOR && found_flag) //&&VisionToGimbal.mode!=0gimbal_mode==GIMBAL_VISION&&
	{
//		PID_calc(&pid_yaw_vision_armor_angle, INS.YawTotalAngle, GIMBAL.yaw_target); //+feedforward_control_calc(&yaw_vision_forward_mechanism,GIMBAL.yaw_target)
//		GIMBAL.output_yaw = PID_calc(&pid_yaw_vision_armor_speed, INS.Gyro[2], pid_yaw_vision_armor_angle.out);
		temp_yaw=PID_calc(&pid_yaw_vision_armor_angle, INS.YawTotalAngle, GIMBAL.yaw_target)+feedforward_control_calc(&yaw_vision_forward_mechanism,GIMBAL.yaw_target); 
		GIMBAL.output_yaw = PID_calc(&pid_yaw_vision_armor_speed, INS.Gyro[2],temp_yaw );
		PID_calc(&pid_pitch_vision_armor_angle, INS.Pitch, GIMBAL.pitch_target);	//+feedforward_control_calc(&pitch_vision_forward_mechanism,GIMBAL.pitch_target)
		GIMBAL.output_pitch = PID_calc(&pid_pitch_vision_armor_speed, INS.Gyro[1], pid_pitch_vision_armor_angle.out); //-0.4*cos(INS.Pitch/180*3.14f);
		
		
//		Modeling_Parameters_yaw.target_yaw_acc=GIMBAL.output_yaw;
//		Modeling_Parameters_yaw.target_yaw_vel=temp_yaw;
	}

	// buff
	else if (mode.vision_switch_state == VISION_SMALL_BUFF || mode.vision_switch_state == VISION_BIG_BUFF) //&&VisionToGimbal.mode!=0gimbal_mode==GIMBAL_VISION&&
	{

		PID_calc(&pid_yaw_vision_buff_angle, INS.YawTotalAngle, GIMBAL.yaw_target);
		GIMBAL.output_yaw = PID_calc(&pid_yaw_vision_buff_speed, INS.Gyro[2], pid_yaw_vision_buff_angle.out);
		PID_calc(&pid_pitch_vision_buff_angle, INS.Pitch, GIMBAL.pitch_target);
		GIMBAL.output_pitch = PID_calc(&pid_pitch_vision_buff_speed, INS.Gyro[1], pid_pitch_vision_buff_angle.out); //-0.4*cos(INS.Pitch/180*3.14f);
	}
	else if(found_flag==0)
	{
		PID_calc(&pid_pitch_angle, INS.Pitch, GIMBAL.pitch_target);
		GIMBAL.output_pitch = PID_calc(&pid_pitch_speed, INS.Gyro[1], pid_pitch_angle.out); //-0.4*cos(INS.Pitch/180*3.14f);
		PID_calc(&pid_yaw_angle, INS.YawTotalAngle, GIMBAL.yaw_target);
		GIMBAL.output_yaw = PID_calc(&pid_yaw_speed, INS.Gyro[2], pid_yaw_angle.out); // z轴角速度INS.Gyro[2]
	}
	else
	{
		GIMBAL.output_yaw = 0;
		GIMBAL.output_pitch = 0;
	}

	GIMBAL.pitch_target = pitch_protect(GIMBAL.pitch_target);
}

void gimbal_mode_rc_idle()
{
	GIMBAL.yaw_target = INS.YawTotalAngle;
	GIMBAL.pitch_target = INS.Pitch;

	GIMBAL.pitch_target = pitch_protect(GIMBAL.pitch_target);
}

/**********************************键鼠控制云台***********************************/
/**
 * @brief gimbal_mode_key_ctrl
 * @note
 * @param
 */
void gimbal_mode_key_ctrl()
{
	switch (mode.gimbal_state)
	{
	case GIMBAL_IDLE:
		gimbal_mode_key_idle();
		break;
	case GIMBAL_NORMAL:
		gimbal_mode_key_normal();
		break;
	case GIMBAL_VISION:
		gimbal_mode_key_vision();
		break;
	default:
		gimbal_mode_key_idle();
		break;
	}
}

void gimbal_mode_key_idle()
{
	GIMBAL.yaw_target = INS.YawTotalAngle;
	GIMBAL.pitch_target = INS.Pitch;

	GIMBAL.pitch_target = pitch_protect(GIMBAL.pitch_target);
}

void gimbal_mode_key_normal()
{
	GIMBAL.yaw_target -= rc_ctrl.mouse.vx * SENSITIVITY_YAW_MOUSE;
	GIMBAL.lowpass_yaw_target = first_order_filter_cali(&yaw_lowpass_key, GIMBAL.yaw_target);

	if (GIMBAL.PT_flag == 0)
	{
		GIMBAL.pitch_target -= rc_ctrl.mouse.vy * SENSITIVITY_PITCH_MOUSE;
	}
	else
	{
		if (fabs(GIMBAL.pitch_target - INS.Pitch) < 2.0f && fabs(-INS.Pitch) > 8)
		{
			if (INS.Pitch < -5.0f)
			{
				GIMBAL.pitch_target = INS.Pitch + 3.0f;
			}
			else if (INS.Pitch > 5.0f)
			{
				GIMBAL.pitch_target = INS.Pitch - 3.0f;
			}
		}
		else if (fabs(-INS.Pitch) <= 8)
		{
			GIMBAL.pitch_target = 0.0f;
			GIMBAL.PT_flag = 0;
		}
	}
	GIMBAL.lowpass_pitch_target = first_order_filter_cali(&pitch_lowpass_key, GIMBAL.pitch_target);
	GIMBAL.pitch_target = pitch_protect(GIMBAL.pitch_target);
	gimbal_u_turn();

	PID_calc(&pid_pitch_angle, INS.Pitch, GIMBAL.lowpass_pitch_target);
	GIMBAL.output_pitch = PID_calc(&pid_pitch_speed, INS.Gyro[1], pid_pitch_angle.out); //-0.4*cos(INS.Pitch/180*3.14f);
	if (GIMBAL.IF_DT_OVER == 1)
	{
		PID_calc(&pid_yaw_angle, INS.YawTotalAngle, GIMBAL.lowpass_yaw_target);
		GIMBAL.output_yaw = PID_calc(&pid_yaw_speed, INS.Gyro[2], pid_yaw_angle.out); // z轴角速度INS.Gyro[2]
	}
	else
	{
		PID_calc(&pid_yaw_angle, INS.YawTotalAngle, GIMBAL.yaw_target);
		GIMBAL.output_yaw = PID_calc(&pid_yaw_speed, INS.Gyro[2], pid_yaw_angle.out); // z轴角速度INS.Gyro[2]
	}
}

void gimbal_mode_key_vision()
{
	if (found_flag)
	{
		if (mode.vision_switch_state == VISION_ARMOR)
		{
			// yaw
			GIMBAL.yaw_target = GIMBAL.yaw_vision_target;
			// pitch
			GIMBAL.pitch_target = GIMBAL.pitch_vision_target;
		}
		else if (mode.vision_switch_state == VISION_SMALL_BUFF || mode.vision_switch_state == VISION_BIG_BUFF)
		{
			// yaw
			GIMBAL.yaw_target = GIMBAL.yaw_vision_target;
			// pitch
			GIMBAL.pitch_target = GIMBAL.pitch_vision_target;
		}
	}
	else
	{
		GIMBAL.yaw_target -= rc_ctrl.mouse.vx * SENSITIVITY_YAW_MOUSE;
		//		GIMBAL.lowpass_yaw_target = first_order_filter_cali(&yaw_lowpass_key, GIMBAL.yaw_target);
		GIMBAL.pitch_target -= rc_ctrl.mouse.vy * SENSITIVITY_PITCH_MOUSE;
		//		GIMBAL.lowpass_pitch_target = first_order_filter_cali(&pitch_lowpass_key, GIMBAL.pitch_target);
	}
	
	if (mode.gimbal_state == GIMBAL_VISION && mode.vision_switch_state == VISION_ARMOR)
	{
		PID_calc(&pid_yaw_vision_armor_angle, INS.YawTotalAngle, GIMBAL.yaw_target);
		GIMBAL.output_yaw = PID_calc(&pid_yaw_vision_armor_speed, INS.Gyro[2], pid_yaw_vision_armor_angle.out);
		PID_calc(&pid_pitch_vision_armor_angle, INS.Pitch, GIMBAL.pitch_target);
		GIMBAL.output_pitch = PID_calc(&pid_pitch_vision_armor_speed, INS.Gyro[1], pid_pitch_vision_armor_angle.out); //-0.4*cos(INS.Pitch/180*3.14f);
	}

	// buff
	else if (mode.gimbal_state == GIMBAL_VISION && (mode.vision_switch_state == VISION_SMALL_BUFF || mode.vision_switch_state == VISION_BIG_BUFF))
	{

		PID_calc(&pid_yaw_vision_buff_angle, INS.YawTotalAngle, GIMBAL.yaw_target);
		GIMBAL.output_yaw = PID_calc(&pid_yaw_vision_buff_speed, INS.Gyro[2], pid_yaw_vision_buff_angle.out);
		PID_calc(&pid_pitch_vision_buff_angle, INS.Pitch, GIMBAL.pitch_target);
		GIMBAL.output_pitch = PID_calc(&pid_pitch_vision_buff_speed, INS.Gyro[1], pid_pitch_vision_buff_angle.out); //-0.4*cos(INS.Pitch/180*3.14f);
	}
	else
	{
		PID_calc(&pid_yaw_angle, INS.YawTotalAngle, GIMBAL.yaw_target);
		GIMBAL.output_yaw = PID_calc(&pid_yaw_speed, INS.Gyro[2], pid_yaw_angle.out); // z轴角速度INS.Gyro[2]
		PID_calc(&pid_pitch_angle, INS.Pitch, GIMBAL.pitch_target);
		GIMBAL.output_pitch = PID_calc(&pid_pitch_speed, INS.Gyro[1], pid_pitch_angle.out); //-0.4*cos(INS.Pitch/180*3.14f);
	}
}
/*********************************其他功能*****************************************/
/**
 * @brief pitch限位
 * @note
 * @param
 */
float pitch_protect(float data)
{
	// pitch
	if (data > 17.0f)
		data = 17.0f;
	else if (data < -31.0f)
		data = -31.0f;
	return data;
}

// 掉头完成判断
void gimbal_task_key_dt_judge(void)
{
	if (GIMBAL.IF_DT_OVER == 0)
	{
		GIMBAL.IF_DT = 0;
		if (fabs(GIMBAL.yaw_target - INS.YawTotalAngle) <= 5)
		{
			GIMBAL.IF_DT_OVER = 1;
		}
		else if (fabs(GIMBAL.yaw_target - INS.YawTotalAngle) > 5)
		{
			GIMBAL.IF_DT_OVER = 0;
		}
	}
	if (GIMBAL.IF_DT_OVER)
		GIMBAL.Follow_stop = 0;
	else
		GIMBAL.Follow_stop = 1;
}

/**
 * @brief 掉头
 * @note
 * @param
 */
void gimbal_u_turn()
{

	if (mode.gimbal_state == GIMBAL_NORMAL)
	{
		if (GIMBAL.IF_DT == 1 && GIMBAL.IF_DT_OVER == 0) // 云台掉头
		{
			GIMBAL.yaw_target = INS.YawTotalAngle + 180;
			CHASSIS.front_set_num ^= 1;
			GIMBAL.Follow_stop = 1;
		}
	}

	gimbal_task_key_dt_judge(); // 云台掉头完成判断
}

int Get_Sign(float a)
{
	int x=(a<0)?(-1):1;
	return x;
}


float tq_limit(float tq)
{
	if(tq>7.5f)
		tq=7.5f;
	if(tq<-7.5f)
		tq=-7.5f;

	return tq;
}
float Modeling_Parameters_cacl(Modeling_Parameters_t Modeling_Parameters)
{
	Modeling_Parameters.target_tq = Modeling_Parameters.Inertia*Modeling_Parameters.target_acc
                                      +Modeling_Parameters.Viscosity_coefficient*Modeling_Parameters.target_vel
                                      //+Modeling_Parameters.Gravity*sin(yaw_vision_set)
                                      +Modeling_Parameters.F_Coulomb*Get_Sign(Modeling_Parameters.target_vel);
	Modeling_Parameters.target_tq = tq_limit(Modeling_Parameters.target_tq);
	
	return Modeling_Parameters.target_tq;
}
