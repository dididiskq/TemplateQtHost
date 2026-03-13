add_library(logger STATIC
    LogManager.h
    LogManager.cpp
    LogWriter.h
    LogWriter.cpp
    LogRotator.h
    LogRotator.cpp
)

target_link_libraries(logger PRIVATE
    Qt6::Core
)

target_include_directories(logger PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
