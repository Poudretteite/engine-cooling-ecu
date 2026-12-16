cmake_minimum_required(VERSION 3.16)
project(engine_cooling_ecu C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Added before our warning flags, so they apply only to our own code.
add_subdirectory(third_party)

add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Werror)

enable_testing()
add_subdirectory(core)
add_subdirectory(tests)
add_subdirectory(sil)
