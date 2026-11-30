cmake_minimum_required(VERSION 3.20)

project(app LANGUAGES C)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)
find_package(SDL3 CONFIG REQUIRED)
find_package(assimp CONFIG REQUIRED)

#add_compile_options(-Wall -Wpedantic -Wextra -Werror)

add_subdirectory(application)
add_subdirectory(draw)
add_subdirectory(struct_utils)
add_subdirectory(h_math)
add_subdirectory(level_editor)