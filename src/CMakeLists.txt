add_executable(${ProjectName}
        main.cpp
        control_task.cpp
        serial_task.cpp
        reading_task.cpp
        #dummy_cmd.cpp
        local_ui_task.cpp
        wifi_task.cpp
        config.cpp
        config.h
        Fmutex.cpp
        Fmutex.h

#        ../inc/ipstack/IPStack.cpp
#        ../inc/ipstack/IPStack.h
#        ../inc/ipstack/lwipopts.h
#        ../inc/ipstack/tls_common.c
#        ../inc/ipstack/picow_tls_client.c
#        ../inc/ipstack/lwipopts_tls.h
#        ../inc/
#        ../inc/i2c/PicoI2C.cpp
#        ../inc/i2c/PicoI2C.h
#        ../inc/
        ../inc/uart/PicoOsUart.cpp
        ../inc/uart/PicoOsUart.h
        ../inc/
        ../inc/modbus/nanomodbus.h
        ../inc/modbus/nanomodbus.c
        ../inc/modbus/ModbusRegister.cpp
        ../inc/modbus/ModbusRegister.h
        ../inc/modbus/ModbusClient.cpp
        ../inc/modbus/ModbusClient.h
        ../inc/
        #        ../inc/display/framebuf.cpp
#        ../inc/display/framebuf.h
#        ../inc/display/mono_vlsb.cpp
#        ../inc/display/mono_vlsb.h
#        ../inc/display/ssd1306.cpp
#        ../inc/display/ssd1306.h
#        ../inc/display/ssd1306os.h
#        ../inc/display/ssd1306os.cpp
)

target_include_directories(${ProjectName} PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
        modbus
        uart
        i2c
        display
        ipstack
)

target_compile_definitions(${ProjectName} PRIVATE
        WIFI_SSID=\"$ENV{WIFI_SSID}\"
        WIFI_PASSWORD=\"$ENV{WIFI_PASSWORD}\"
        NO_SYS=0            # don't want NO_SYS (generally this would be in your lwipopts.h)
        PICO_CYW43_ARCH_DEFAULT_COUNTRY_CODE=CYW43_COUNTRY_FINLAND
)

target_link_libraries(${ProjectName} 
        pico_stdlib
        hardware_i2c
        FreeRTOS-Kernel-Heap4
#        pico_cyw43_arch_lwip_sys_freertos
#        pico_lwip_mbedtls
        #pico_mbedtls

)

# Ignore warnings from lwip code
set_source_files_properties(
        ${PICO_LWIP_PATH}/src/apps/altcp_tls/altcp_tls_mbedtls.c
        PROPERTIES
        COMPILE_OPTIONS "-Wno-unused-result"
)

pico_add_extra_outputs(${ProjectName})

# Disable usb output, enable uart output
pico_enable_stdio_usb(${PROJECT_NAME} 0)
pico_enable_stdio_uart(${PROJECT_NAME} 1)
