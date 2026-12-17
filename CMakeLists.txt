cmake_minimum_required(VERSION 3.16)
project(MatrixRain LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(terminal_lib STATIC
    shared/windows_terminal.cpp
)
target_include_directories(terminal_lib PUBLIC shared)

add_executable(matrix_rain
    matrix_cli/main.cpp
    matrix_cli/matrix_effect.cpp
)
target_link_libraries(matrix_rain PRIVATE terminal_lib)

add_executable(letitsnow
    letitsnow/main.cpp
    letitsnow/snow_effect.cpp
)
target_link_libraries(letitsnow PRIVATE terminal_lib)
