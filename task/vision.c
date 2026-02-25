#include "vision.h"
#include "cmsis_os.h"
#include "mode_task.h"
#include "ins_task.h"
#include "gimbal_task.h"
#include "referee.h"
#include "usbd_cdc_if.h"
#include "bsp_dwt.h"
#include "CRC8_CRC16.h"
#include "string.h"
uint8_t buf[43] = {0};
uint32_t vision_time = 0;
float vision_delta = 0;
uint16_t TX_OK_FLAG=0;
extern INS_t INS;
uint16_t found_flag;

GimbalToVision_t GimbalToVision;
VisionToGimbal_t VisionToGimbal;
extern GIMBAL_t GIMBAL;
extern pid_type_def pid_yaw_vision_armor_angle;
extern pid_type_def pid_yaw_vision_armor_speed;
extern pid_type_def pid_pitch_vision_armor_angle;
extern pid_type_def pid_pitch_vision_armor_speed;
int32_t vision_cnt;

void vision_start(void const * argument)
{
  /* USER CODE BEGIN vision_start */
  /* Infinite loop */
  for(;;)
  {
		vision_tx();
		
    vTaskDelay(1);
  }
  /* USER CODE END vision_start */
}

//视觉接收
void vision_rx(uint8_t *buff)
{
	VisionToGimbal.head[0]=buff[0];
	VisionToGimbal.head[1]=buff[1];
	
	if(buff[0]=='S'&&buff[1]=='P')
	{
		VisionToGimbal.mode=buff[2];
		if(buff[2]==0)
			found_flag=0;
		else
			found_flag=1;
		for(int i=0;i<4;i++)
		{
			VisionToGimbal.yaw.data[i]=buff[i+3];
			VisionToGimbal.yaw_vel.data[i]=buff[i+7];
			VisionToGimbal.yaw_acc.data[i]=buff[i+11];
			VisionToGimbal.pitch.data[i]=buff[i+15];
			VisionToGimbal.pitch_vel.data[i]=buff[i+19];
			VisionToGimbal.pitch_acc.data[i]=buff[i+23];
		}
		
		if(mode.vision_switch_state!=VISION_CLOSE)
		{
			VisionToGimbal.Yaw_add=VisionToGimbal.yaw.d/2/PI*360 - INS.Yaw;
			if(VisionToGimbal.pitch.d>-18.0f&&VisionToGimbal.pitch.d<21.0f)
				VisionToGimbal.Pitch_add=VisionToGimbal.pitch.d/2/PI*360 - INS.Pitch;
			else
				VisionToGimbal.Pitch_add=0;
			if(VisionToGimbal.Yaw_add> 180.0f)//过零处理
			VisionToGimbal.Yaw_add-=360.0f;
		else if(VisionToGimbal.Yaw_add<- 180.0f)
			VisionToGimbal.Yaw_add+=360.0f;
		}
		else
		{
			VisionToGimbal.Yaw_add=0;
			VisionToGimbal.Pitch_add=0;
		}
		


		
		GIMBAL.yaw_vision_target=VisionToGimbal.Yaw_add+INS.YawTotalAngle;
		GIMBAL.pitch_vision_target=VisionToGimbal.Pitch_add+INS.Pitch;
	}
}

void Tx_Handle(GimbalToVision_t *data)
{
	data->head[0]='S';
  data->head[1]='P';
  data->mode=mode.vision_switch_state;
  data->q[0].d=INS.q[0];
  data->q[1].d=INS.q[1];
  data->q[2].d=INS.q[2];
  data->q[3].d=INS.q[3];
  data->yaw.d=INS.Yaw*0.01745f;
  data->yaw_vel.d=INS.Gyro[2];
  data->pitch.d=INS.Pitch*0.01745f;
  data->pitch_vel.d=INS.Gyro[1];
  data->bullet_speed.d=23;
  data->bullet_count.d=0;
  
}

//视觉发送
void vision_tx(void)
{
	Tx_Handle(&GimbalToVision);
	

	
	memcpy(buf    ,&GimbalToVision.head,2);
  memcpy(buf + 2 , &GimbalToVision.mode,1);
  memcpy(buf + 3 , &GimbalToVision.q ,16);
  memcpy(buf + 19 ,&GimbalToVision.yaw  ,4 );
  memcpy(buf + 23 ,&GimbalToVision.yaw_vel  ,4 );
  memcpy(buf + 27 ,&GimbalToVision.pitch  , 4);
  memcpy(buf + 31 ,&GimbalToVision.pitch_vel  ,4 );
  memcpy(buf + 35 ,&GimbalToVision.bullet_speed  ,4 );
  memcpy(buf + 39 ,&GimbalToVision.bullet_count  ,2 );
	
	
		append_CRC16_check_sum(buf,43);
	if(verify_CRC16_check_sum(buf,43))
		TX_OK_FLAG=1;
	else
		TX_OK_FLAG=0;
	CDC_Transmit_FS(buf,sizeof(buf));//usb发送
}




