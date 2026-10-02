#include "config.h"

#include <climits>
#include <sstream>

void control_co2 (co2_control &c, modbus_data *val, uint16_t target_co2)
{
	// initialize timestamp
	static absolute_time_t co2_timestamp = get_absolute_time();

	switch (c)
	{
		case co2_control::IDLE:
		{
			// if current co2 level is lower than desired co2 level and valve is closed
			if (val->co2 < (float)target_co2)
			{
				//open co2 valve (The relay that controls CO2 injection valve is connected to GPIO27)
				gpio_put(CO2_VALVE, true);

				//debug print
				printf("co2 valve open!\n");

				//take a timestamp
				co2_timestamp = get_absolute_time();

				// change to the next state
				c = co2_control::VALVE_OPEN;
			}
			break;
		}
		case co2_control::VALVE_OPEN:
		{
			// if 1 second has passed
			if (get_absolute_time() - co2_timestamp >= CO2_TIMEOUT_1S)
			{
				// close the valve
				gpio_put(CO2_VALVE, false);

				//debug print
				printf("co2 valve closed!\n");

			   	// update timestamp
			   	co2_timestamp = get_absolute_time();

				// change to the next state
				c = co2_control::STABILIZING;
			}
			break;
		}
		case co2_control::STABILIZING:
		{

			printf("Stabilizing..\n");
			//if 30 seconds has passed and co2 level is stabilizing
			if (get_absolute_time() - co2_timestamp >= CO2_TIMEOUT_30S)
			{
				// update timestamp
				co2_timestamp = get_absolute_time();

				// return to idle state
				c = co2_control::IDLE;
			}
			break;
		}
	}
}

void control_task_func(void *param)
{
	// Task specific initializations
	modbus_data val{};
	uart_data ud{.echo = false};

	uint16_t target_co2 = 1500;
	co2_control c = co2_control::IDLE;
	auto meas_queue = *(QueueHandle_t*) param;
	PicoOsUart u(0, 0, 1, 115200);
	gpio_init(CO2_VALVE);
	gpio_set_dir(CO2_VALVE, GPIO_OUT);

	printf("Please choose the command:\n\n"
	 "* 'ssid' - ssid.\n"
	 "* 'wifi' - password.\n"
	 "* 'reset' - restore to default.\n"
	 "* 'co2' to set target CO2 level (in ppm).\n"
	 "* 'echo' to display measured values'.\n");

	while (true)
	{
		// if there are characters received by UART
		if(ud.count = u.read(ud.buffer, 63, 30); ud.count > 0)
		{
			// interpret the commands
			command_interpreter(u, &ud, &target_co2);
		}

		// meas_queue blocking read
		const auto rv = xQueueReceive(meas_queue, &val, portMAX_DELAY);

		if (rv == pdPASS)
		{
			if (ud.echo)
			{
				printf("RH=%5.1f%%\n", val.rh);
				printf("T=%5.1f\n", val.t);
				printf("CO2=%5.1f\n", val.co2);
				printf("Target CO2=%d\n", target_co2);
			}
		}
		else
		{
			printf("Error reading from the queue.\n");
		}
		
		// Poll state machine
		control_co2(c, &val, target_co2);
	}
}


