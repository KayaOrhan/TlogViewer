add_executable(tlog_dump
    tlog_dump/main.cpp
)

target_link_libraries(tlog_dump
    PRIVATE
        tlog_core
)
