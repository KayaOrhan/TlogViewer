add_library(tlog_core STATIC
    TlogParser.h
    TlogParser.cpp
)

target_include_directories(tlog_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_include_directories(tlog_core
    SYSTEM PUBLIC
        ${CMAKE_SOURCE_DIR}/third_party/c_library_v2
)

target_compile_definitions(tlog_core
    PUBLIC
        MAVLINK_USE_MESSAGE_INFO
)

target_compile_features(tlog_core PUBLIC cxx_std_20)
