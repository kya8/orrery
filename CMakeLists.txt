cmake_minimum_required(VERSION 3.25)
project(Orrery VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
if(MSVC)
    add_compile_options(/utf-8)
endif()

# find_package honors the Qt6_ROOT environment variable for local kits.
find_package(Qt6 6.8 REQUIRED COMPONENTS Core)
option(WORKSHOP_TUI_ONLY "Build the terminal UI independently of the exercises" OFF)
add_executable(orrery
    src/main.cpp
    src/course.cpp
    src/lessons.cpp
    src/runner.cpp
    src/tui/workshop.cpp
    src/tui/job.cpp
    src/tui/screen.cpp
    src/tui/markdown.cpp
    src/tui/terminal.cpp
)
target_link_libraries(orrery PRIVATE Qt6::Core)
target_compile_definitions(orrery PRIVATE ORRERY_VERSION="${PROJECT_VERSION}")
if(WIN32)
    target_sources(orrery PRIVATE src/tui/terminal_windows.cpp)
    target_compile_definitions(orrery PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/qt-bin.txt"
        CONTENT "$<TARGET_FILE_DIR:Qt6::Core>")
else()
    target_sources(orrery PRIVATE src/tui/terminal_unix.cpp)
endif()

add_executable(qt-runner runners/qt/main.cpp)
target_link_libraries(qt-runner PRIVATE Qt6::Core)
add_dependencies(orrery qt-runner)

if(NOT WORKSHOP_TUI_ONLY)
    # A half-written exercise CMakeLists.txt must not break the launcher.
    enable_testing()
    include(runners/qt/Lessons.cmake)
endif()
