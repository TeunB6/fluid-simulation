cmake_minimum_required(VERSION 3.22)

project(FluidSimulation LANGUAGES CXX C)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --- dependencies ---------------------------------------------------------
find_package(glfw3 REQUIRED)

include(FetchContent)

# glm: use the system package if present, otherwise download it
find_package(glm QUIET)
if(NOT glm_FOUND)
    FetchContent_Declare(glm
        GIT_REPOSITORY https://github.com/g-truc/glm.git
        GIT_TAG 1.0.1)
    FetchContent_MakeAvailable(glm)
endif()

# glad: downloaded and generated at configure time (needs python3 + jinja2)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
FetchContent_Declare(glad
    GIT_REPOSITORY https://github.com/Dav1dde/glad.git
    GIT_TAG v2.0.8
    SOURCE_SUBDIR cmake)
FetchContent_MakeAvailable(glad)
glad_add_library(glad STATIC API gl:core=3.3)

# --- simulation library (no graphics deps) ----------------------------------
add_library(grid_fluid STATIC src/grid.cpp src/simulator.cpp src/scenarios.cpp)
target_include_directories(grid_fluid PUBLIC include)

option(FLUID_PROFILING "Enable the scope profiler (prints a timing table on exit)" ON)
if(NOT FLUID_PROFILING)
    target_compile_definitions(grid_fluid PUBLIC FLUID_NO_PROFILE)
endif()

find_package(OpenMP REQUIRED)
target_link_libraries(grid_fluid PUBLIC OpenMP::OpenMP_CXX)

# --- app ------------------------------------------------------------------
add_executable(main apps/main.cpp src/renderer.cpp)
target_compile_definitions(main PRIVATE SHADER_DIR="${CMAKE_SOURCE_DIR}/shaders")
target_link_libraries(main PRIVATE grid_fluid glad glfw glm::glm ${CMAKE_DL_LIBS})
