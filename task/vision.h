#include "struct_typedef.h"
#include "stdbool.h"



typedef union
{
	float  d;
	uint8_t data[4];
}vision_data_float;

typedef union{
	uint16_t d;
	uint8_t  data[2];
}vision_data_u16;



typedef struct
{
	uint8_t head[2];
	uint8_t mode;//0空闲 1自瞄 2小符 3大符
	vision_data_float q[4];//wxyz顺序
	vision_data_float yaw;//角度(弧度)
	vision_data_float yaw_vel;//速度
	vision_data_float pitch;
	vision_data_float pitch_vel;
	vision_data_float bullet_speed;//弹速
	vision_data_u16 bullet_count;//子弹累计发送次数
	uint16_t crc16;
	
}GimbalToVision_t;


typedef struct
{
	uint8_t head[2];
	uint8_t mode;//0不控制 1控制云台但不开火 2控制云台且开火
	vision_data_float yaw;
	vision_data_float yaw_vel;
	vision_data_float yaw_acc;//角加速度
	vision_data_float pitch;
	vision_data_float pitch_vel;
	vision_data_float pitch_acc;
	uint16_t crc16;
	float Yaw_add;
	float Pitch_add;

	
}VisionToGimbal_t;

void vision_rx(uint8_t *buff);
void vision_tx(void);
bool IF_DISCERN(void);
bool judge_shoot(void);

extern VisionToGimbal_t VisionToGimbal;
