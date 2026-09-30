#pragma once

#include "event_groups.h"
#include "semphr.h"

#include <cstdint>

#define DEFAULT_CO2_SET_POINT 1500

void reading_task_func(void *param);
void control_task_func(void *param);
void wifi_task_func(void *param);
void local_ui_task_func(void *param);

extern EventGroupHandle_t event_group;
#define DATA_READY_EVENT 1

struct system_data {
	uint8_t status;
	float co2;
	uint16_t target_co2;
	float t;
	float rh;
	uint16_t fan_speed;
};

class Shared_System_Data
{
	struct system_data data;
	SemaphoreHandle_t data_mutex;

public:
	Shared_System_Data();
	Shared_System_Data(const Shared_System_Data &) = delete; /* Disable copy constructors */

	void set_data(struct system_data);
	struct system_data get_data();

	inline void reset_system_data()
	{
		data.status = 0x00;
		data.co2 = 0.0f;
		data.target_co2 = DEFAULT_CO2_SET_POINT;
		data.t = 0.0f;
		data.fan_speed = 0;
	}

};

extern Shared_System_Data shared_system_data;
