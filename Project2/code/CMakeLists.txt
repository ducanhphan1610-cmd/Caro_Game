cmake_minimum_required(VERSION 3.15)
project(caro C)
set(CMAKE_C_STANDARD 11)

include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(raylib)

add_executable(caro main.c event.c ui.c ai.c board.c rules.c)
target_link_libraries(caro raylib)
if(MSVC)
    target_compile_options(caro PRIVATE /utf-8)
endif()
