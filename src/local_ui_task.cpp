#include "config.h"

void local_ui_task_func(void *param)
{
	// Task specific initializations
	PicoOsUart u(0, 0, 1, 115200);
	uart_data ud{};
	auto s = shared_system_data.get_data();
	input_validation_state i = input_validation_state::IDLE;

	while (true)
	{
		user_input_sm(i, &ud, &s, u);
	};
}
