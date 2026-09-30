#include "config.h"

// void control_co2(modbus_data *val, const double target_co2)
// {
// 	// if current co2 level is lower than desired co2 level and valve is closed
// 	if (val->co2 < target_co2 && !val->co2_stabilizing)
// 	{
// 		//open co2 valve (The relay that controls CO2 injection valve is connected to GPIO27)
// 		gpio_put(CO2_VALVE, true);
//
// 		//set the flag
// 		val->co2_stabilizing = true;
//
// 		// take a timestamp
// 		val->co2_timestamp = get_absolute_time();
//
// 		//debug print
// 		printf("co2 valve open!\n");
// 	}
//
// 	// if 1 second has passed and co2 level is stabilizing
//    	if (get_absolute_time() - val->co2_timestamp >= CO2_TIMEOUT_1S && val->co2_stabilizing)
//    	{
// 		// close the valve
// 		gpio_put(CO2_VALVE, false);
//
//    		// update timestamp
//    		val->co2_timestamp = get_absolute_time();
//
//    		//debug print
//    		printf("co2 valve closed!\n");
// 	}
//
// 	// if 30 seconds has passed and co2 level is stabilizing
// 	if (get_absolute_time() - val->co2_timestamp >= CO2_TIMEOUT_30S && val->co2_stabilizing)
// 	{
// 		// open the valve
// 		gpio_put(CO2_VALVE, true);
//
// 		// update timestamp
// 		val->co2_timestamp = get_absolute_time();
//
// 		//set the flag
// 		val->co2_stabilizing = false;
//
// 		//debug print
// 		printf("co2 valve opened!\n");
// 	}
// }

void control_co2 (co2_control &c, modbus_data *val)
{
	// initialize timestamp
	static absolute_time_t co2_timestamp = get_absolute_time();

	switch (c)
	{
		case co2_control::IDLE:
		{
			// if current co2 level is lower than desired co2 level and valve is closed
			if (val->co2 < (float)val->target_co2)
			{
				//open co2 valve (The relay that controls CO2 injection valve is connected to GPIO27)
				gpio_put(CO2_VALVE, true);

				//take a timestamp
				co2_timestamp = get_absolute_time();

				//debug print
				printf("co2 valve open!\n");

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

			   	// update timestamp
			   	co2_timestamp = get_absolute_time();

			   	//debug print
			   	printf("co2 valve closed!\n");

				// change to the next state
				c = co2_control::STABILIZING;
			}
			break;
		}
		case co2_control::STABILIZING:
		{
			//if 30 seconds has passed and co2 level is stabilizing
			if (get_absolute_time() - co2_timestamp >= CO2_TIMEOUT_30S)
			{
				// update timestamp
				co2_timestamp = get_absolute_time();

				//debug prints
				printf("co2 valve opened! Stabilizing..\n");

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
	co2_control c = co2_control::IDLE;
	auto meas_queue = *(QueueHandle_t*) param;

	gpio_init(CO2_VALVE);
	gpio_set_dir(CO2_VALVE, GPIO_OUT);

	while (true)
	{
		// meas_queue blocking read
		const auto rv = xQueueReceive(meas_queue, &val, portMAX_DELAY);

		if (rv == pdPASS)
		{
			printf("RH=%5.1f%%\n", val.rh);
			printf("T=%5.1f\n", val.t);
			printf("CO2=%5.1f\n", val.co2);

			// CO2 controlling injection valve
			//control_co2(&val, target_co2);

			// // small delay to release CPU time
			// vTaskDelay(pdMS_TO_TICKS(1000));
		}
		else
		{
			printf("Error reading from the queue.\n");
		}

		// Poll state machine
		control_co2(c, &val);
	}
}


