#include "FreeRTOS.h"
#include "task.h"

#include "config.h"

#define READING_TASK_STACK_SIZE 512
#define READING_TASK_PRIORITY (tskIDLE_PRIORITY + 5)

#define CONTROL_TASK_STACK_SIZE 512
#define CONTROL_TASK_PRIORITY (tskIDLE_PRIORITY + 3)

#define WIFI_TASK_STACK_SIZE 512
#define WIFI_TASK_PRIORITY (tskIDLE_PRIORITY + 1)
#define LOCAL_UI_TASK_STACK_SIZE 512

#define SERIAL_TASK_STACK_SIZE 512
#define COMMUNICATION_TASK_PRIORITY (tskIDLE_PRIORITY + 1)

/* This is needed for runtime statistics */
#include "hardware/timer.h"
extern "C" {
	uint32_t read_runtime_ctr(void)
	{
		return timer_hw->timerawl;
	}
}

/* Stack overflow check */
extern "C" {
	void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
	{
		if (pcTaskName != NULL) {
			panic("Stack overflow: %s", pcTaskName);
		} else {
			panic("Stack overflow of unnamed task");
		}
	}
}

int main()
{
	stdio_init_all();

	printf("\nBoot\n");

	event_group = xEventGroupCreate();

	auto meas_queue = xQueueCreate(64, sizeof(system_data));

	if( meas_queue == nullptr )
	{
		printf("Queue was not created and must not be used.\n");
		return 1;
	}

	auto talkback_cmd_queue = xQueueCreate(10, CMD_BUF_SIZE);

	if( talkback_cmd_queue == nullptr )
	{
		printf("Queue was not created and must not be used.\n");
		return 1;
	}

	xTaskCreate(reading_task_func, "Reading", READING_TASK_STACK_SIZE, &meas_queue, READING_TASK_PRIORITY, nullptr);
	xTaskCreate(control_task_func, "Control", CONTROL_TASK_STACK_SIZE, &meas_queue, CONTROL_TASK_PRIORITY, nullptr);
	xTaskCreate(wifi_task_func, "WIFI", WIFI_TASK_STACK_SIZE, nullptr, WIFI_TASK_PRIORITY, nullptr);
	xTaskCreate(local_ui_task_func, "Local UI", LOCAL_UI_TASK_STACK_SIZE, nullptr, COMMUNICATION_TASK_PRIORITY, nullptr);
	xTaskCreate(serial_task_func, "Serial", READING_TASK_STACK_SIZE, &talkback_cmd_queue, COMMUNICATION_TASK_PRIORITY, nullptr);
	xTaskCreate(dummy_cmd_func, "Dummy commands", SERIAL_TASK_STACK_SIZE, &talkback_cmd_queue, COMMUNICATION_TASK_PRIORITY, nullptr);

	vTaskStartScheduler();
	while (true) {};
}
