add_library(data STATIC
    CircularBuffer.h
    DataPipeline.h
)

target_link_libraries(data PRIVATE
    Qt6::Core
)

target_include_directories(data PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
