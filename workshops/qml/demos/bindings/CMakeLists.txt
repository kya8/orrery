cmake_minimum_required(VERSION 3.25)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(Bindings LANGUAGES CXX)
    set(CMAKE_CXX_STANDARD 23)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)
    find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickControls2)
    qt_standard_project_setup(REQUIRES 6.8)
endif()

qt_add_executable(bindings main.cpp)
qt_add_qml_module(bindings
    URI SignalBench
    SOURCES gain.hpp
    QML_FILES Main.qml Meter.qml
)
target_link_libraries(bindings PRIVATE Qt6::Quick Qt6::QuickControls2)
