//
// Created by Konstantin Kovalev on 5.10.2026.
//

#include "config.h"

void dummy_cmd_func(void *param)
{
	auto talkback_cmd_queue = *(QueueHandle_t *)param;

	const char * dummy_cmds[] =
	{
		"co2",
		"echo",
		"reset",
		"ssid blabla",
		"oasswird bleble"
	};

	const char * dummy_cmd = "echo";

	int i = 0;

	while (true)
	{
		if (xQueueSend(talkback_cmd_queue, dummy_cmds[i % 5], portMAX_DELAY) == pdTRUE)
		{

		}
		else
		{
			printf("error writing to the queue.\n");
		}

		i++;
		vTaskDelay(pdMS_TO_TICKS(3000));
	};

}
