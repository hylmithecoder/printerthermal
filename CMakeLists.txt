cmake_minimum_required(VERSION 3.10)
project(PrinterThermalLib)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB_RECURSE SOURCE_FILES src/*.cpp)
file(GLOB_RECURSE HEADER_FILES include/*.hpp)

add_executable(PrinterThermalLib ${SOURCE_FILES} ${HEADER_FILES})

target_include_directories(PrinterThermalLib PRIVATE include)
