#include "FreeRTOS.h"

#include "config.h"

void wifi_task_func(void *param)
{
	struct system_data data;

	// /* Wait for first round of data */
	// EventBits_t bits = xEventGroupWaitBits(event_group, DATA_READY_EVENT, pdFALSE, pdTRUE, portMAX_DELAY);

	while (true)
	{
		data = shared_system_data.get_data();
		std::cout << "SSID: " << data.wifi_ssid << std::endl;
		std::cout << "Password: " << data.wifi_password << std::endl;
		vTaskDelay(pdMS_TO_TICKS(1000));
	};
}
