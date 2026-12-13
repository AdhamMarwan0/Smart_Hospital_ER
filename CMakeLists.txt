cmake_minimum_required(VERSION 3.16)

project(SmartHospitalQt VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(SmartHospitalQt
    main.cpp
    MainWindow.h
    MainWindow.cpp
    HospitalEngine.h
    HospitalEngine.cpp
)

target_link_libraries(SmartHospitalQt PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

target_compile_definitions(SmartHospitalQt PRIVATE QT_DISABLE_DEPRECATED_BEFORE=0x050F00)

if (MSVC)
    target_compile_options(SmartHospitalQt PRIVATE /W4)
else()
    target_compile_options(SmartHospitalQt PRIVATE -Wall -Wextra -Wpedantic)
endif()
