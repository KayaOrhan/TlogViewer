cmake_minimum_required(VERSION 3.16)

project(TlogViewer VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(core)
add_subdirectory(tools)

find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 Concurrent Positioning Location)

qt_standard_project_setup(REQUIRES 6.10)

qt_add_executable(appTlogViewer
    main.cpp
)

set(QML_SOURCES
    qml/Main.qml
    qml/FileScreen.qml
    qml/TimelineBar.qml
    qml/RawDataView.qml
    qml/MapView.qml
)

foreach(qml_file IN LISTS QML_SOURCES)
    get_filename_component(qml_name ${qml_file} NAME)
    set_source_files_properties(${qml_file} PROPERTIES QT_RESOURCE_ALIAS ${qml_name})
endforeach()

qt_add_qml_module(appTlogViewer
    URI TlogViewer
    DEPENDENCIES
        QtPositioning
    SOURCES
        app/PacketModel.h
        app/PacketModel.cpp
        app/PlaybackController.h
        app/PlaybackController.cpp
    QML_FILES
        ${QML_SOURCES}
)

set_target_properties(appTlogViewer PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_include_directories(appTlogViewer
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/app
)

target_link_libraries(appTlogViewer
    PRIVATE
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::Concurrent
        Qt6::Positioning
        Qt6::Location
        tlog_core
)

install(TARGETS appTlogViewer
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
