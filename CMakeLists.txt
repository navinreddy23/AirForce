# The bundled SFML 2.5.1 declares cmake_minimum_required(VERSION 3.0.2), which CMake 4.x
# rejects outright. Raising this floor here does not fix that on its own, so the
# compatibility minimum is also requested below, before descending into it.
cmake_minimum_required(VERSION 3.16)

# Enable debug symbols by default.
# Must be done before project(), and before add_subdirectory(SFML-2.5.1) -- SFML forces
# CMAKE_BUILD_TYPE to Release itself if it is still undefined by the time it is added.
# Configure with -DCMAKE_BUILD_TYPE=Release for an optimised build.
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Choose the type of build (Debug or Release)" FORCE)
endif()

project(AirForce LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(EXECUTABLE_NAME "AirForce")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/build)

# Lets the bundled SFML's cmake_minimum_required(VERSION 3.0.2) survive CMake >= 4.0.
# Ignored by older CMake, so it is safe to set unconditionally. If a future CMake drops
# this escape hatch too, configure with -DCMAKE_POLICY_VERSION_MINIMUM=3.5.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

add_subdirectory(SFML-2.5.1)

# CONFIGURE_DEPENDS re-runs the glob at build time, so new src/*.cpp files are picked up
# without a manual re-configure.
file(GLOB SOURCES CONFIGURE_DEPENDS "src/*.cpp")

add_executable(${EXECUTABLE_NAME} ${SOURCES})

# The previous "set(CMAKE_CXX_FLAGS, ...)" had a stray comma, so it defined a variable
# literally named "CMAKE_CXX_FLAGS," and -Wall was never actually passed to the compiler.
# Scoped to our own target so the bundled SFML sources stay quiet.
target_compile_options(${EXECUTABLE_NAME} PRIVATE -Wall -Wextra)

# Absolute asset location baked in at configure time, so the game runs from any working
# directory. src/assets.cpp falls back to ../Assets and ./Assets if this path is gone
# (e.g. the binary was copied elsewhere).
target_compile_definitions(${EXECUTABLE_NAME} PRIVATE
    AIRFORCE_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/Assets")

target_link_libraries(${EXECUTABLE_NAME} PRIVATE
    sfml-graphics sfml-window sfml-system sfml-audio)
