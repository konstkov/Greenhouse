#pragma once

#include "FreeRTOS.h"
#include "pico/stdio.h"
#include "hardware/gpio.h"
#include <cstring>
#include "queue.h"
#include "pico/util/queue.h"
#include <stdatomic.h>
#include "event_groups.h"
#include <ctime>
#include <cstdio>
#include <iostream>
#include "../inc/modbus/ModbusClient.h"
#include "../inc/modbus/ModbusRegister.h"
#include "../inc/uart/PicoOsUart.h"
#include <sstream>
#include "event_groups.h"
#include "semphr.h"

#include <cstdint>

#define US_IN_S 1000000
#define CO2_TIMEOUT_1S ( 1 * US_IN_S )
#define CO2_TIMEOUT_30S ( 30 * US_IN_S )
#define DELAY 20
#define BUF_SIZE 64
#define CO2_VALVE 27
#define CO2_SET_UPPER_LIMIT 1500
#define CO2_SET_LOWER_LIMIT 400
#define CO2_SAFETY_LIMIT 2000

#define UART_NR 1
#define UART_TX_PIN 4
#define UART_RX_PIN 5
#define BAUD_RATE 9600
#define STOP_BITS 2

#define DATA_READY_EVENT 1
#define DEFAULT_CO2_SET_POINT 1500

struct uart_data
{
	uint8_t buffer[64];
	std::string line;
	std::string arg1;
	std::string arg2;
	std::string arg3;
	int count;
	uint16_t value;
	bool echo;
};

enum class co2_control
{
	IDLE,
	VALVE_OPEN,
	STABILIZING
};

enum class input_validation_state
{
	IDLE,
	INPUT_PARSING,
	CMD_INTERPRETER,
};

extern EventGroupHandle_t event_group;

struct system_data
{
	uint8_t status;
	float co2;
	uint16_t target_co2;
	float t;
	float rh;
	uint16_t fan_speed;
};

struct measurements
{

};

void reading_task_func(void *param);
void control_task_func(void *param);
void wifi_task_func(void *param);
void local_ui_task_func(void *param);
void user_input_sm(input_validation_state &i, uart_data *ud, system_data *s, PicoOsUart &u);

class Shared_System_Data
{
	// private:
	struct system_data data;
	SemaphoreHandle_t data_mutex;

public:
	Shared_System_Data();
	Shared_System_Data(const Shared_System_Data &) = delete; /* Disable copy constructors */

	void set_data(struct system_data);
	struct system_data get_data();

	// inline void reset_system_data()
	// {
	// 	data.status = 0x00;
	// 	data.co2 = 0.0f;
	// 	data.target_co2 = DEFAULT_CO2_SET_POINT;
	// 	data.t = 0.0f;
	// 	data.fan_speed = 0;
	// }

	// Ideally should be everything that needs to be persistent, also network credentials
	inline void reset_system_data()
	{
		data.status = 0x00;
		data.target_co2 = DEFAULT_CO2_SET_POINT;
	}
};

extern Shared_System_Data shared_system_data;
extern bool echo;