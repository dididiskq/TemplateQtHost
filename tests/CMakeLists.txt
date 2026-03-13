cmake_minimum_required(VERSION 3.20)
project(TemplateQtHostTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Test)

enable_testing()

add_executable(test_core
    test_thread_manager.cpp
    test_eventbus.cpp
)

target_link_libraries(test_core PRIVATE
    Qt6::Core
    Qt6::Test
    core
)

add_test(NAME test_core COMMAND test_core)

add_executable(test_logger
    test_logmanager.cpp
)

target_link_libraries(test_logger PRIVATE
    Qt6::Core
    Qt6::Test
    logger
)

add_test(NAME test_logger COMMAND test_logger)

add_executable(test_config
    test_configmanager.cpp
)

target_link_libraries(test_config PRIVATE
    Qt6::Core
    Qt6::Test
    config
)

add_test(NAME test_config COMMAND test_config)

add_executable(test_modbus_protocol
    test_modbus_protocol.cpp
)

target_link_libraries(test_modbus_protocol PRIVATE
    Qt6::Core
    Qt6::Test
    protocol
)

add_test(NAME test_modbus_protocol COMMAND test_modbus_protocol)
