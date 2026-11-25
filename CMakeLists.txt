cmake_minimum_required(VERSION 3.16)

project(BeautySalon VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 COMPONENTS Widgets QUIET)
if(NOT Qt6_FOUND)
    find_package(Qt5 COMPONENTS Widgets REQUIRED)
    set(QT_LIB_PREFIX Qt5)
else()
    set(QT_LIB_PREFIX Qt6)
endif()

set(SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src")
set(INC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")

set(PROJECT_SOURCES "")

if(EXISTS "${SRC_DIR}")
    file(GLOB_RECURSE SRC_CPP CONFIGURE_DEPENDS "${SRC_DIR}/*.cpp")
    file(GLOB_RECURSE SRC_H CONFIGURE_DEPENDS "${SRC_DIR}/*.h")
    list(APPEND PROJECT_SOURCES ${SRC_CPP} ${SRC_H})
endif()

if(EXISTS "${INC_DIR}")
    file(GLOB_RECURSE INC_CPP CONFIGURE_DEPENDS "${INC_DIR}/*.cpp")
    file(GLOB_RECURSE INC_H CONFIGURE_DEPENDS "${INC_DIR}/*.h")
    list(APPEND PROJECT_SOURCES ${INC_CPP} ${INC_H})
endif()

add_executable(BeautySalon ${PROJECT_SOURCES}
    README.md)

target_include_directories(BeautySalon PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${SRC_DIR}"
    "${INC_DIR}"
)

target_link_libraries(BeautySalon PRIVATE
    ${QT_LIB_PREFIX}::Widgets
)

if(MSVC)
    target_compile_options(BeautySalon PRIVATE /W4 /utf-8)
else()
    target_compile_options(BeautySalon PRIVATE -Wall -Wextra -Wpedantic)
endif()