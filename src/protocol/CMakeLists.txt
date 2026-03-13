add_library(protocol STATIC
    AbstractProtocol.h
    AbstractProtocol.cpp
    ProtocolFactory.h
    ModbusRTU/ModbusRTUProtocol.h
    ModbusRTU/ModbusRTUProtocol.cpp
    HCIU/HCIUProtocolFrameParser.h
    HCIU/HCIUProtocolFrameParser.cpp
)

target_link_libraries(protocol PRIVATE
    Qt6::Core
)

target_include_directories(protocol PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
