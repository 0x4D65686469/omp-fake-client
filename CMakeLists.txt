cmake_minimum_required(VERSION 3.20)
project(omp-fake-client LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(OPENMP_CLIENT_BUILD ON CACHE BOOL "" FORCE)

add_subdirectory(RakNet)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(raknet PRIVATE -w)
elseif(MSVC)
    target_compile_options(raknet PRIVATE /w)
endif()

add_executable(omp-fake-client
    src/main.cpp
)
target_link_libraries(omp-fake-client PRIVATE raknet)

target_include_directories(omp-fake-client PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/RakNet/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/RakNet/Include/raknet
)

if(WIN32)
    target_link_libraries(omp-fake-client PRIVATE Ws2_32)
endif()