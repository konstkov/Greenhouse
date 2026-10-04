#include "config.h"

#include <climits>
#include <sstream>

void control_co2 (co2_control &c, system_data *s)
{
	// initialize timestamp
	static absolute_time_t co2_timestamp = get_absolute_time();

	switch (c)
	{
		case co2_control::IDLE:
		{
			// if current co2 level is lower than desired co2 level and valve is closed
			if (s->co2 < (float)s->target_co2)
			{
				//open co2 valve (The relay that controls CO2 injection valve is connected to GPIO27)
				gpio_put(CO2_VALVE, true);

				//debug print
				if (echo) printf("co2 valve open!\n");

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
				if (echo) printf("co2 valve closed!\n");

			   	// update timestamp
			   	co2_timestamp = get_absolute_time();

				//update status (1 - stabilization on, 0 << 4 for co2 valve)
				s->status |= 1 << 4;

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
			if (echo) printf("Stabilizing..(%llu s)\n", timeout / US_IN_S);

			//if 30 seconds has passed and co2 level is stabilizing
			if (timeout >= CO2_TIMEOUT_30S)
			{
				// update timestamp
				co2_timestamp = get_absolute_time();

				//update status (0 - stabilization off, 0 << 4 for co2 valve)
				s->status &= ~(1 << 4);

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
	auto s = shared_system_data.get_data();
	co2_control c = co2_control::IDLE;
	auto meas_queue = *(QueueHandle_t*) param;
	bool first_data = true;

	gpio_init(CO2_VALVE);
	gpio_set_dir(CO2_VALVE, GPIO_OUT);

	// main section
	while (true)
	{
		// meas_queue blocking read
		const auto rv = xQueueReceive(meas_queue, &s, portMAX_DELAY);

		if (rv == pdPASS)
		{
			if (echo)
			{
				printf("RH=%5.1f%%\n", s.rh);
				printf("T=%5.1f\n", s.t);
				printf("CO2=%5.1f ppm\n", s.co2);
				printf("Target CO2=%d\n", s.target_co2);
				printf("Fan speed: %d\n", s.fan_speed);

				for (int i = 0; i < 8; i++)
				{
					printf("Status code #%d: %u\n", i, (s.status >> i) & 1);
				}
			}

			// First data set since bootup?
			if (first_data)
			{
				// Data ready event group set
				xEventGroupSetBits(event_group, DATA_READY_EVENT);
				first_data = false;
			}

			// Poll co2 state machine
			control_co2(c, &s);

			// Update system's shared data
			shared_system_data.set_data(s);
		}
		else
		{
			printf("Error reading from the queue.\n");
		}
	}
}

