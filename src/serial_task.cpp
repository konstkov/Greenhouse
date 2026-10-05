//
// Created by Konstantin Kovalev on 4.10.2026.
//

#include "config.h"

void display_instructions()
{
	printf("\nPlease choose the command:\n\n"
	 "* 'ssid' followed by ssid value.\n"
	 "* 'password' followed by password value.\n"
	 "* 'reset' - restore to default.\n"
	 "* 'co2' to set target CO2 level (in ppm).\n"
	 "* 'echo' to display measured values'.\n\n");
}

bool is_digits(const std::string &str)
{
	// Source - https://stackoverflow.com/a/8889045
	// Posted by Blastfurnace
	// Retrieved 2026-10-03, License - CC BY-SA 3.0
	return str.find_first_not_of("0123456789") == std::string::npos;
}

bool val_validator(uart_data *ud)
{
	// is int value (second token) all numerical and contain values?
	if (is_digits(ud->arg2) && !ud->arg2.empty())
	{
		// convert std::string to int
		ud-> value = std::stoi(ud->arg2);
		return true;
	}
	return false;
}

bool input_parser(uart_data *ud, PicoOsUart &u)
{
	// echo command to terminal
	u.write(ud->buffer, ud->count);
	ud->buffer[ud->count] = '\0';
	ud->line += reinterpret_cast<const char *>(ud->buffer);
	// if enter pressed
	if(ud->line.find_first_of("\n\r") != std::string::npos)
	{
		//echo 'enter' to terminal
		u.send("\n");

		// create a string stream from line
		std::istringstream input(ud->line);

		//extract three tokens
		input >> ud->arg1;
		input >> ud->arg2;
		input >> ud->arg3;

		// clear the entered line
		ud->line.clear();
		return true;
	}
	return false;
}



void command_interpreter(uart_data *ud, system_data *s)
{
	/* all commands use format 'cmd <val>' (2 args),
	except commands 'echo' and 'reset' (only 1 arg)
	we want to make sure user doesn't give too many arguments */
	if (!ud->arg2.empty() && ud->arg3.empty())
	{
		if(ud->arg1 == "ssid")
		{
			// set WiFi SSID
			s->wifi_ssid = ud->arg2.c_str();
		}
		else if (ud->arg1 == "password")
		{
			// set WiFi password
			s->wifi_password = ud->arg2.c_str();
		}
		else if (ud->arg1 == "co2")
		{
			// is the second arg a valid int value and there is nothing else after 2 args?
			if (val_validator(ud))
			{
				// set target co2 level
				if (ud->value <= CO2_SET_UPPER_LIMIT && ud->value >= CO2_SET_LOWER_LIMIT)
				{
					s->target_co2 = ud->value;

					// after changing target_co2 value, write local copy of shared_data struct to private member of shared system data
					shared_system_data.set_data(*s);

					//debug print
					printf("Target co2 level is set to:%d\n", s->target_co2);

				}
				else
				{
					printf("Error, target co2 value should be within 400-1500 ppm range.\n");
				}
			}
			else
			{
				printf("Error, the value should only contain digits between 0 and 9.\n");
			}
		}
		else
		{
			printf("Invalid command.\n");
		}
	}
	else if (ud->arg2.empty())
	{
		if (ud->arg1 == "reset")
		{
			// reset to factory settings
			shared_system_data.reset_system_data();

			//debug print
			printf("Resetting system to factory settings...\n");
		}
		else if (ud->arg1 == "echo")
		{
			// enable terminal echo
			if (!echo)
			{
				printf("Echo ON!\n");
				echo = true;
			}
			else
			{
				printf("Echo OFF!\n");
				echo = false;
			}
		}
		else
		{
			printf("Invalid command.\n");
		}
	}
	else
	{
		printf("Invalid command.\n");
	}

	ud->arg1.clear();
	ud->arg2.clear();
	ud->arg3.clear();
}

void user_input_sm(input_validation_state &i, input_mode &im, uart_data *ud, system_data *s, PicoOsUart &u, const QueueHandle_t &talkback_cmd_queue)
{
	switch (i)
	{
		case input_validation_state::IDLE:
		{
			//if user chose UART mode
			if (im == input_mode::UART)
			{ // if there are characters received by UART
				if(ud->count = u.read(ud->buffer, 63, 30); ud->count > 0)
					// or there are any commands from thingspeak in the queue
				{
					// //turn off the terminal echo if user is typing
					// echo = false;

					// parse the user input
					i = input_validation_state::INPUT_PARSING;
				}
			}
			//if user chose Thingspeak mode
			if (im == input_mode::THINGSPEAK)
			{
				if (xQueueReceive(talkback_cmd_queue, &ud->buffer, 0) == pdTRUE)
				{
					std::cout << "Thingspeak cmd: " << ud->buffer << std::endl;
					i = input_validation_state::INPUT_PARSING;
				}
			}
			//if user chose Thingspeak mode
			if (im == input_mode::UI)
			{
				// get commands from user interface
				i = input_validation_state::INPUT_PARSING;
			}
			break;
		}
		case input_validation_state::INPUT_PARSING:
		{
			// parse the user input and split it into tokens
			if (input_parser(ud, u))
			{
				// change to the next state
				i = input_validation_state::CMD_INTERPRETER;
			}
			else
			{
				i = input_validation_state::IDLE;
			}
			break;
		}

		case input_validation_state::CMD_INTERPRETER:
		{
			command_interpreter(ud, s);
			i = input_validation_state::IDLE;
			break;
		}
	}
}

void serial_task_func(void *param)
{
	// Task specific initializations
	PicoOsUart u(0, 0, 1, 115200);
	uart_data ud{};
	auto s = shared_system_data.get_data();
	input_validation_state i = input_validation_state::IDLE;
	input_mode im = input_mode::THINGSPEAK;
	auto talkback_cmd_queue = *(QueueHandle_t *)param;

	// Print instructions for the user
	display_instructions();

	while (true)
	{
		user_input_sm(i,im, &ud, &s, u, talkback_cmd_queue);
	};
}
