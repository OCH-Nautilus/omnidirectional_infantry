#include "CAN_receive.h"
#include "bsp_can.h"
#include "CAN_receive.h"
#include "remote_control.h"
#include "bsp_rc.h"
#include "pid.h"

typedef struct
{
	float last_speed[3];
	uint32_t last_shoot_num;
	float shoot_average_speed;
	float fix_num;
	float temp_num;
	float shoot_target_speed;
	int16_t output[2];
}shoot_t;

void shoot_init(void);
void frictiongear_calc(void);
void temp_shoot(void);
void shoot_speed_adjust(void);
extern shoot_t SHOOT;
