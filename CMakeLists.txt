cmake_minimum_required(VERSION 3.20)

project(omp-fake-client
    VERSION 0.2.0
    DESCRIPTION "Fake SA-MP/open.mp client"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(OFC_STRICT_WARNINGS "Enable strict warnings" ON)

# RakNet submodule
set(OPENMP_CLIENT_BUILD ON CACHE BOOL "" FORCE)
add_subdirectory(RakNet)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(raknet PRIVATE -w)
elseif(MSVC)
    target_compile_options(raknet PRIVATE /w)
endif()

# Application
add_executable(omp-fake-client
    src/main.cpp
    src/app/application.cpp
    src/cli/parser.cpp
    src/log/logger.cpp
    src/math/math.cpp
    src/net/client.cpp
    src/net/auth.cpp
    src/util/signal.cpp
)

target_include_directories(omp-fake-client SYSTEM PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/RakNet/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/RakNet/Include/raknet
)
target_include_directories(omp-fake-client PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/RakNet
)

target_link_libraries(omp-fake-client PRIVATE raknet)
target_compile_definitions(omp-fake-client PRIVATE OPENMP_CLIENT_BUILD)

if(WIN32)
    target_link_libraries(omp-fake-client PRIVATE Ws2_32)
endif()

if(OFC_STRICT_WARNINGS)
    include(cmake/CompilerWarnings.cmake)
    ofc_set_strict_warnings(omp-fake-client)
endif()