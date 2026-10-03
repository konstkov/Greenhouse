#include "FreeRTOS.h"

#include "config.h"

Shared_System_Data shared_system_data;
EventGroupHandle_t event_group;
bool echo;

Shared_System_Data::Shared_System_Data()
{
	reset_system_data();
	data_mutex = xSemaphoreCreateMutex();
}

void Shared_System_Data::set_data(struct system_data new_data)
{
	xSemaphoreTake(data_mutex, portMAX_DELAY);
	data = new_data;
	xSemaphoreGive(data_mutex);
}

struct system_data Shared_System_Data::get_data()
{
	xSemaphoreTake(data_mutex, portMAX_DELAY);
	struct system_data new_data = data;
	xSemaphoreGive(data_mutex);
	return new_data;
}
