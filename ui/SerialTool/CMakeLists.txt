set(SERIAL_TOOL_SOURCES
    SerialTool.cpp
)

set(SERIAL_TOOL_HEADERS
    SerialTool.h
)

set(SERIAL_TOOL_UI
    SerialTool.ui
)

qt_add_library(SerialTool STATIC
    ${SERIAL_TOOL_SOURCES}
    ${SERIAL_TOOL_HEADERS}
    ${SERIAL_TOOL_UI}
)

target_link_libraries(SerialTool PRIVATE
    Qt6::Widgets
    Qt6::SerialPort
    logger
    protocol
    communication
)

target_include_directories(SerialTool PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
