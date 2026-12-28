cmake_minimum_required(VERSION 3.25)
project(QmlWorkshop LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(QT_QML_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml")
if(MSVC)
    add_compile_options(/utf-8)
endif()

# find_package honors the Qt6_ROOT environment variable for local kits.
find_package(Qt6 6.8 REQUIRED COMPONENTS Core)
option(WORKSHOP_TUI_ONLY "Build the terminal UI independently of the exercises" OFF)
add_executable(workshop
    src/main.cpp
    src/lessons.cpp
    src/tui/workshop.cpp
    src/tui/job.cpp
    src/tui/screen.cpp
    src/tui/markdown.cpp
    src/tui/terminal.cpp
)
target_link_libraries(workshop PRIVATE Qt6::Core)
if(WIN32)
    target_sources(workshop PRIVATE src/tui/terminal_windows.cpp)
    target_compile_definitions(workshop PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/qt-bin.txt"
        CONTENT "$<TARGET_FILE_DIR:Qt6::Core>")
else()
    target_sources(workshop PRIVATE src/tui/terminal_unix.cpp)
endif()
if(WORKSHOP_TUI_ONLY)
    # A half-written exercise CMakeLists.txt must not break the launcher.
    return()
endif()

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickControls2 QuickTest Test)
qt_standard_project_setup(REQUIRES 6.8)
message(STATUS "Qt ${Qt6_VERSION} from ${Qt6_DIR}")

# Two small tools shared by the course. Build a local test host so macOS
# can load the QML plugins you compile in the final section.
qt_add_executable(preview src/preview.cpp)
target_link_libraries(preview PRIVATE Qt6::Quick Qt6::QuickControls2)
qt_add_executable(quick_checks src/quick_checks.cpp)
target_link_libraries(quick_checks PRIVATE Qt6::QuickTest Qt6::Quick Qt6::QuickControls2)

add_subdirectory(demos/observatory)
add_subdirectory(demos/bindings)

enable_testing()
option(WORKSHOP_SOLUTIONS "Use reference answers in a separate build tree" OFF)
include(cmake/Lessons.cmake)

add_lesson(01-kit)
add_lesson(02-events)
add_lesson(03-tools)
add_lesson(04-objects)
add_lesson(05-bindings)
add_lesson(06-components)
add_lesson(07-signals)
add_lesson(08-layouts)
add_lesson(09-delegates)
add_lesson(10-states)
add_lesson(11-properties)
add_lesson(12-methods)
add_lesson(13-connections)
add_lesson(14-model)
add_lesson(15-capstone)
