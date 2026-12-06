
cmake_minimum_required(VERSION 3.22)

# Project configuration
project(MiniFactory LANGUAGES C CXX ASM)

# Default build configuration
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# Export compilation commands for development tools
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# C language configuration
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

# C++ language configuration
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C compiler: ${CMAKE_C_COMPILER}")
message(STATUS "C++ compiler: ${CMAKE_CXX_COMPILER}")

# STM32 firmware executable
add_executable(${PROJECT_NAME})

# STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Application sources
target_sources(${PROJECT_NAME} PRIVATE
    Core/Inc/machine_fsm.c
    Core/Src/test_machine_fsm.c
    Core/Src/cpp_test.cpp
    Core/Src/stepper_test.cpp

    Core/App/FSM/event.cpp
    Core/App/FSM/transition.cpp
    Core/App/FSM/state.cpp
    Core/App/FSM/statemachine.cpp
    Core/App/Drivers/stepper28byj48.cpp
)

# Application include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    Core/App/FSM
    Core/App/Drivers
)

# Remove incorrect implicit library dependency
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Link STM32 libraries
target_link_libraries(${PROJECT_NAME}
    stm32cubemx
)