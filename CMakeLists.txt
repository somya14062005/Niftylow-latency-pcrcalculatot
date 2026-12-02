cmake_minimum_required(VERSION 3.12)
project(NiftyEdge VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-Wall -Werror -Wextra -pedantic)

set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")
set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g -fsanitize=address,undefined")

include_directories(include)

add_executable(writer_daemon src/writer_daemon.cpp)
target_link_libraries(writer_daemon PRIVATE pthread rt)

add_executable(shm_reader src/shm_reader.cpp)
target_link_libraries(shm_reader PRIVATE pthread rt)

add_executable(test_pcr tests/test_pcr.cpp)
target_link_libraries(test_pcr PRIVATE pthread rt)
