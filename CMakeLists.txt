cmake_minimum_required(VERSION 3.20)
project(TemplateQtHost VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

if(MSVC)
    add_compile_options(/W4 /WX-)
    add_compile_options(/utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    if(MSVC)
        add_compile_options(/O2)
    else()
        add_compile_options(-O2)
    endif()
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

find_package(Qt6 COMPONENTS 
    Core 
    Gui 
    Widgets 
    Network 
    SerialPort
    SerialBus
    Concurrent
    Charts
)

if(NOT Qt6_FOUND)
    find_package(Qt6 6.5 REQUIRED COMPONENTS 
        Core 
        Gui 
        Widgets 
        Network
        SerialPort
        Concurrent
    )
endif()

if(NOT Qt6_FOUND)
    message(FATAL_ERROR "Qt6 not found. Please install Qt 6.5+ and set CMAKE_PREFIX_PATH")
endif()

qt_standard_project_setup()

add_subdirectory(src/core)
add_subdirectory(src/communication)
add_subdirectory(src/protocol)
add_subdirectory(src/data)
add_subdirectory(src/device)
add_subdirectory(src/logger)
add_subdirectory(src/config)
add_subdirectory(src/alarm)
add_subdirectory(ui)
add_subdirectory(apps)

enable_testing()
add_subdirectory(tests)

add_custom_target(deploy
    COMMAND ${CMAKE_COMMAND} -E echo "Deploying application..."
    DEPENDS TemplateQtHost
)
