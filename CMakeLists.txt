cmake_minimum_required(VERSION 3.16)
project(MatrixRain LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(matrix_rain
    src/main.cpp
    src/windows_terminal.cpp
    src/matrix_effect.cpp
)

if(WIN32)
    target_link_libraries(matrix_rain WIN32)
endif()
