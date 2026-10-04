#include "config.h"

void reading_task_func(void *param)
{
	// Task specific initializations
	// modbus_data m{};
	auto meas_queue = *(QueueHandle_t *)param;
	auto uart{std::make_shared<PicoOsUart>(UART_NR, UART_TX_PIN, UART_RX_PIN, BAUD_RATE,
					       STOP_BITS)};
	auto rtu_client{std::make_shared<ModbusClient>(uart)};
	ModbusRegister co2(rtu_client, 240, 256);
	ModbusRegister rh(rtu_client, 241, 256);
	ModbusRegister t(rtu_client, 241, 257);
	ModbusRegister produal(rtu_client, 1, 0);

	while (true)
	{
		// fetch the latest values on each iteration
		auto s = shared_system_data.get_data();
		uint16_t read_value = 0;

		/* read and convert the values, read error_status to the corresponding bit
		 (0 << 0) - rh, (0 << 1) - co2, (0 << 2) - t
		 status codes: read successfully: 0; error/exception: 1 */

		// clear first three bits on each iteration
		for (int i = 0; i < 3; i++)
		{
			s.status &= ~(1 << i);
		}


		s.status |= rh.read(read_value) << 0;
		s.rh = (float)(read_value / 10.0);

		s.status |= co2.read(read_value) << 1;
		s.co2 = (float)read_value;

		s.status |= t.read(read_value) << 2;
		s.t = (float)read_value / 10;

		// // save the data changes in  shared system data object
		// shared_system_data.set_data(s);

		if (s.co2 > 2000)
		{
			// adjust fan speed (10 V, max speed)
			produal.write(1000);
			s.fan_speed = 100;

			//update status (1 - on, 0 << 3 for fan)
			s.status |= 1 << 3;

			// debug print
			printf("fan on, speed: 100 persent.\n");
		} else
		{
			// adjust fan speed (0 V, fan off)
			produal.write(0);
			s.fan_speed = 0;

			//update status (0 - off, 0 << 3 for fan)
			s.status &= ~(1 << 3);
		}

		// sent the whole struct of values to the queue read by control task
		xQueueSend(meas_queue, &s, 0);

		// little delay to release CPU
		vTaskDelay(pdMS_TO_TICKS(1000));
	}
}
