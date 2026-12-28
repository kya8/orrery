cmake_minimum_required(VERSION 3.24)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(Observatory LANGUAGES CXX)
    set(CMAKE_CXX_STANDARD 23)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)
    find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickControls2)
    qt_standard_project_setup(REQUIRES 6.8)
endif()

qt_add_executable(observatory main.cpp)
qt_add_qml_module(observatory
    URI Lunar
    SOURCES moon.hpp
    QML_FILES Main.qml MoonFace.qml Horizon.qml
)
target_link_libraries(observatory PRIVATE Qt6::Quick Qt6::QuickControls2)
