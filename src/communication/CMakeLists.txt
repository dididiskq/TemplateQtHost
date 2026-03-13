add_library(communication STATIC
    AbstractCommunication.h
    AbstractCommunication.cpp
    SerialCommunication/SerialCommunication.h
    SerialCommunication/SerialCommunication.cpp
    NetworkCommunication/TcpCommunication.h
    NetworkCommunication/TcpCommunication.cpp
    NetworkCommunication/UdpCommunication.h
    NetworkCommunication/UdpCommunication.cpp
    ProtocolFrameParser.h
    ProtocolFrameParser.cpp
)

target_link_libraries(communication PRIVATE
    Qt6::Core
    Qt6::Network
    Qt6::SerialPort
    Qt6::SerialBus
)

target_include_directories(communication PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
