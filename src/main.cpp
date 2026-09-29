#include "FreeRTOS.h"
#include "task.h"

#include "config.h"

#define READING_TASK_STACK_SIZE 512
#define READING_TASK_PRIORITY (tskIDLE_PRIORITY + 5)

#define CONTROL_TASK_STACK_SIZE 512
#define CONTROL_TASK_PRIORITY (tskIDLE_PRIORITY + 3)

#define WIFI_TASK_STACK_SIZE 512
#define LOCAL_UI_TASK_STACK_SIZE 512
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
	xTaskCreate(reading_task_func, "Reading", READING_TASK_STACK_SIZE, nullptr, READING_TASK_PRIORITY, nullptr);
	xTaskCreate(control_task_func, "Control", CONTROL_TASK_STACK_SIZE, nullptr, CONTROL_TASK_PRIORITY, nullptr);
	xTaskCreate(wifi_task_func, "WIFI", WIFI_TASK_STACK_SIZE, nullptr, COMMUNICATION_TASK_PRIORITY, nullptr);
	xTaskCreate(local_ui_task_func, "Local UI", LOCAL_UI_TASK_STACK_SIZE, nullptr, COMMUNICATION_TASK_PRIORITY, nullptr);

	vTaskStartScheduler();
	while (true) {};
}
