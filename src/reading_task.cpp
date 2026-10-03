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

		// read and convert the values
		s.rh = (float)(rh.read() / 10.0);
		s.co2 = (float)co2.read();
		s.t = (float)t.read() / 10;

		xQueueSend(meas_queue, &s, 0);

		// // save the data changes in  shared system data object
		// shared_system_data.set_data(s);

		if (s.co2 > 2000) {
			// adjust fan speed (10 V, max speed)
			produal.write(1000);

			// debug print
			printf("fan on, speed: 100 persent.\n");
		} else {
			// adjust fan speed (0 V, fan off)
			produal.write(0);
		}
		vTaskDelay(pdMS_TO_TICKS(1000));
	}
}
