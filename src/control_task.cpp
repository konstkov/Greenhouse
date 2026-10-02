#include "config.h"

#include <climits>
#include <sstream>

void control_co2 (co2_control &c, system_data *val, uint16_t target_co2)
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
			// calculate time since co2 valve was closed
			auto timeout = get_absolute_time() - co2_timestamp;

			//debug print
			printf("Stabilizing..(%llu s)\n", timeout / US_IN_S);

			//if 30 seconds has passed and co2 level is stabilizing
			if (timeout >= CO2_TIMEOUT_30S)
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
	//modbus_data val{};
	auto s = shared_system_data.get_data();
	uart_data ud{.echo = false};

	co2_control c = co2_control::IDLE;
	auto meas_queue = *(QueueHandle_t*) param;
	PicoOsUart u(0, 0, 1, 115200);
	gpio_init(CO2_VALVE);
	gpio_set_dir(CO2_VALVE, GPIO_OUT);

	printf("\nPlease choose the command:\n\n"
	 "* 'ssid' - ssid.\n"
	 "* 'wifi' - password.\n"
	 "* 'reset' - restore to default.\n"
	 "* 'co2' to set target CO2 level (in ppm).\n"
	 "* 'echo' to display measured values'.\n\n");

	while (true)
	{
		printf("Target co2 inside control task before change:%d\n", s.target_co2);

		// meas_queue blocking read
		const auto rv = xQueueReceive(meas_queue, &s, portMAX_DELAY);

		if (rv == pdPASS)
		{
			if (ud.echo)
			{
				printf("RH=%5.1f%%\n", s.rh);
				printf("T=%5.1f\n", s.t);
				printf("CO2=%5.1f ppm\n", s.co2);
				printf("Target CO2=%d\n", s.target_co2);
			}
		}
		else
		{
			printf("Error reading from the queue.\n");
		}

		// if there are characters received by UART
		if(ud.count = u.read(ud.buffer, 63, 30); ud.count > 0)
		{
			// interpret the commands
			command_interpreter(u, &ud, &s);
		}

		printf("Target co2 inside control task after change:%d\n", s.target_co2);

		// after changing target_co2 value, write local copy of shared_data struct to private member of shared system data
		shared_system_data.set_data(s);

		// Poll state machine
		control_co2(c, &s, s.target_co2);
	}
}

