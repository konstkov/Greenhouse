add_executable(${ProjectName}
        main.cpp
        reading_task.cpp
        control_task.cpp
        wifi_task.cpp
        local_ui_task.cpp
        config.cpp
        config.h
)

target_include_directories(${ProjectName} PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
)

target_compile_definitions(${ProjectName} PRIVATE
)

target_link_libraries(${ProjectName}
        pico_stdlib
        FreeRTOS-Kernel-Heap4
)


pico_add_extra_outputs(${ProjectName})

# Disable usb output, enable uart output
pico_enable_stdio_usb(${PROJECT_NAME} 0)
pico_enable_stdio_uart(${PROJECT_NAME} 1)
