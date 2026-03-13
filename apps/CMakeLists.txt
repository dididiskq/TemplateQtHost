add_executable(TemplateQtHost WIN32
    main.cpp
)

target_link_libraries(TemplateQtHost PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::SerialPort
    core
    logger
    config
    communication
    protocol
    data
    device
    alarm
    MainWindow
    Widgets
    SerialTool
)

target_include_directories(TemplateQtHost PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/ui
)

if(WIN32)
    set_target_properties(TemplateQtHost PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()
