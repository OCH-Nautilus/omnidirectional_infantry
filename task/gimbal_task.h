#include "cmsis_os.h"
#include "pid.h"
#include "CAN_receive.h"
#include "remote_control.h"
#include "ins_task.h"
#include "bsp_can.h"

typedef struct
{
	float yaw_target;
	float pitch_target;
	float yaw_vision_target;
	float pitch_vision_target;
	float last_yaw_vision_target;
	float lowpass_yaw_target;
	float lowpass_pitch_target;
	uint16_t vision_block;
	float output_yaw;
	float output_pitch;
	uint16_t last_mode;
	uint16_t PT_flag;
	uint32_t DT_Time;
	uint16_t IF_DT_OVER;
	uint16_t IF_DT;
	uint16_t IF_FOLLOW_ALLOW;
	uint16_t Follow_stop;		 // 底盘停止跟随标志位
	uint16_t temp_chassis_mode;
	uint16_t weak_flag;

	float big_pitch_target;
	float big_pitch_output;
	float kalman_pitch_target;
}GIMBAL_t;

typedef struct
{
  float Inertia;//云台转动惯量
  float Viscosity_coefficient; //粘滞系数
  float Gravity;//重力矩
  float F_Coulomb; //库伦力
  
  float target_acc;//经过pid算出来的目标加速度
  float target_vel;//目标角速度
  float target_tq;//通过建模算出来的最佳力矩
}Modeling_Parameters_t;
//力矩=转动惯量乘以角加速度+粘滞系数乘以角速度+重力矩乘以sin(角度)+库伦摩擦力乘以角速度的方向
//  力矩T = Inertia*target_yaw_acc + Viscosity_coefficient * target_yaw_vel +Gravity*sin(target_angle) + F_Coulomb*sign(target_yaw_vel)

float pitch_protect(float data);
void gimbal_init(void);
void gimbal_assignment(void);
void gimbal_pid_calc(void);
void gimbal_u_turn(void);
void gimbal_mode_rc_normal(void);
void gimbal_mode_rc_idle(void);
void gimbal_mode_rc_vision(void);
void gimbal_mode_key_idle(void);
void gimbal_mode_key_vision(void);
void gimbal_mode_key_normal(void);
void gimbal_mode_key_ctrl(void);
void gimbal_mode_rc_ctrl(void);
int Get_Sign(float a);
float Modeling_Parameters_cacl(Modeling_Parameters_t Modeling_Parameters);
float tq_limit(float tq);
extern GIMBAL_t GIMBAL;

