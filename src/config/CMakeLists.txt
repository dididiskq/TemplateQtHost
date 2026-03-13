add_library(config STATIC
    ConfigManager.h
    ConfigManager.cpp
)

target_link_libraries(config PRIVATE
    Qt6::Core
)

target_include_directories(config PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
