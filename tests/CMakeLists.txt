
cmake_minimum_required(VERSION 3.22)

project(MiniFactoryTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()

add_executable(test_statemachine
    test_statemachine.cpp

    ../Core/App/FSM/event.cpp
    ../Core/App/FSM/state.cpp
    ../Core/App/FSM/transition.cpp
    ../Core/App/FSM/statemachine.cpp
)

target_include_directories(test_statemachine PRIVATE
    ../Core/App/FSM
)

add_test(
    NAME StateMachineTests
    COMMAND test_statemachine
)
