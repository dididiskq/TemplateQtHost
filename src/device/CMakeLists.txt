add_library(device STATIC
    AbstractDevice.h
    DeviceManager.h
)

target_link_libraries(device PRIVATE
    Qt6::Core
)

target_include_directories(device PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
