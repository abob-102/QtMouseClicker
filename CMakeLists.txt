cmake_minimum_required(VERSION 3.21)

project(QtMouseClicker VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_add_executable(QtMouseClicker WIN32
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/mousecontroller.cpp
    src/mousecontroller.h
    src/positionpickerbutton.cpp
    src/positionpickerbutton.h
    src/customoverlayitem.cpp
    src/customoverlayitem.h
)

target_link_libraries(QtMouseClicker PRIVATE Qt6::Widgets user32)
target_compile_definitions(QtMouseClicker PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)

if(MSVC)
    target_compile_options(QtMouseClicker PRIVATE /W4 /permissive-)
else()
    target_compile_options(QtMouseClicker PRIVATE -Wall -Wextra -Wpedantic)
endif()

set_target_properties(QtMouseClicker PROPERTIES
    WIN32_EXECUTABLE TRUE
    OUTPUT_NAME "MouseClicker"
)
