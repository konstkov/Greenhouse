//
// Created by Konstantin Kovalev on 1.10.2026.
//

#include "config.h"

void command_interpreter(PicoOsUart &u, uart_data *ud, system_data *s)
{
	u.write(ud->buffer, ud->count);
	ud->buffer[ud->count] = '\0';
	ud->line += reinterpret_cast<const char *>(ud->buffer);
	if(ud->line.find_first_of("\n\r") != std::string::npos)
	{
		u.send("\n");
		std::istringstream input(ud->line);
		//std::string cmd;
		input >> ud->cmd;

		// extract int value
		input >> ud->value;

		if(ud->cmd == "ssid" || ud->cmd == "SSID")
		{
			// uint32_t i = 0;
			// input >> i;

		}
		else if (ud->cmd == "wifi" || ud->cmd == "WIFI")
		{

		}
		else if (ud->cmd == "reset" || ud->cmd == "RESET")
		{
			// reset to factory settings
			shared_system_data.reset_system_data();

			//debug print
			printf("Resetting system to factory settings...\n");
		}
		else if (ud->cmd == "co2" || ud->cmd == "CO2")
		{
			// set target co2 level
			if (ud->value <= CO2_SET_UPPER_LIMIT && ud->value >= CO2_SET_LOWER_LIMIT)
			{
				s->target_co2 = ud->value;

				//debug print
				printf("Target co2 level is set to:%d\n", s->target_co2);
			}
			else
			{
				printf("Error, target co2 value should be within 400-1500 ppm range.\n");
			}

		}
		else if (ud->cmd == "echo" || ud->cmd == "ECHO")
		{
			// enable terminal echo
			if (!ud->echo)
			{
				printf("Echo ON!\n");
				ud->echo = true;
			}
			else
			{
				printf("Echo OFF!\n");
				ud->echo = false;
			}
		}
		else
		{
			printf("Error, invalid command.\n");
		}

		// clear the entered line
		ud->line.clear();
	}
}
