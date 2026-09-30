#include "config.h"

void reading_task_func(void *param)
{
    // Task specific initializations
    modbus_data m{ .target_co2 = 1500 };
    auto meas_queue = *(QueueHandle_t*) param;
    auto uart {std::make_shared<PicoOsUart>(UART_NR, UART_TX_PIN, UART_RX_PIN, BAUD_RATE, STOP_BITS)};
    auto rtu_client{std::make_shared<ModbusClient>(uart)};
    ModbusRegister co2(rtu_client, 240, 256);
    ModbusRegister rh(rtu_client, 241, 256);
    ModbusRegister t(rtu_client, 241, 257);
    ModbusRegister produal(rtu_client, 1, 0);

    while (true)
    {
        m.rh = (float)(rh.read() / 10.0);
        //vTaskDelay(pdMS_TO_TICKS(DELAY));

        m.co2 = (float)co2.read();
        //vTaskDelay(pdMS_TO_TICKS(DELAY));

        m.t = (float)t.read() / 10;
        xQueueSend(meas_queue, &m, 0);


        if (m.co2 > 2000)
        {
            // adjust fan speed (10 V, max speed)
            produal.write(1000);

            //debug print
            printf("fan on, speed: 100 persent.\n");
        }
        else
        {
            // adjust fan speed (0 V, fan off)
            produal.write(0);
            //debug print
            printf("fan off.\n");
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}