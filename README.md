# MiniFactory

MiniFactory is a personal **work-in-progress miniature industrial automation line**, designed to explore embedded software, motor control, sensing, industrial communication and PLC supervision.

The goal is to build a real, modular demonstrator: design the mechanics, print the parts, wire the electronics, implement the firmware, and validate the entire process.

> **Status December 2026:** The STM32 firmware project compiles and the initial finite-state machine (FSM) has passed host-side unit tests. The full production line, motor drivers, PLC and communications are **not yet integrated**.

## 1. Planned system

A small 3D-printed conveyor moves a container through two stations:

1. **Solid dosing:** two fixed ingredient hoppers dispense into a weighing hopper. Once the required mass is reached, a servo-controlled gate releases the solids into the container on the conveyor.
2. **Liquid dosing:** two motorized syringe mechanisms dispense liquids into the container. The initial syringe size is **10 mL**.

### Actuators (provisional)

| ID | Function | Proposed technology |
| --- | --- | --- |
| M1 | Conveyor drive | 5 V geared DC motor; PWM through an H-bridge |
| M2 | Solid dispenser A | Geared stepper motor, such as 28BYJ-48 |
| M3 | Solid dispenser B | Geared stepper motor, such as 28BYJ-48 |
| M4 | Weighing-hopper gate | Small servo motor, such as SG90 |
| M5 | Syringe pump A | Bipolar stepper motor and leadscrew |
| M6 | Syringe pump B | Bipolar stepper motor and leadscrew |

Final motor, driver, mechanical and electrical choices will depend on testing. Other planned inputs include conveyor-position sensors, syringe homing switches, a load cell with HX711, and motor diagnostics.

## 2. Planned control architecture

```text
Windows PC
  PLC / supervision (planned)
        |
        | Modbus TCP (planned)
        v
Raspberry Pi 4
  Communications gateway (planned)
        |
        | CAN bus (planned)
        v
STM32 Nucleo-F446RE
  C/C++ firmware, FSM and hardware drivers
        |
        +---- Motor drivers -> M1 ... M6
        +---- Sensors, limit switches, load cell
```

The STM32 is intended to handle local control and faults. The Raspberry Pi and PC layers are future integrations, not implemented features.

## 3. Repository and FSM

The embedded project uses STM32CubeMX-generated code, STM32 HAL / FreeRTOS, CMake, and the ARM GNU toolchain. The FSM lives under `Core/App/FSM/`.

| File | Purpose |
| --- | --- |
| `state.hpp/.cpp` | `SMState`, IDs and `enter`, `update`, `exit` callbacks |
| `event.hpp/.cpp` | `SMEvent`, priorities and bounded event queues |
| `transition.hpp` | Mapping `(currentStateId, eventId)` to `nextStateId` |
| `statemachine.hpp/.cpp` | Lifecycle and event-driven state transitions |
| `Core/Src/` | STM32 application and existing embedded test/demo code |

### Current FSM semantics

- `start()` starts from `INITIALIZED` and invokes the initial state's `enter()` callback once.
- `update()` runs only in `RUNNING` and processes at most **one event per call**.
- Priority is **HIGH > MEDIUM > LOW**; each queue preserves FIFO order.
- On a valid transition, the callback sequence is **old `exit(event)` -> new `enter(event)` -> new `update(nullptr)`**.
- With no queued event, the current state's `update(nullptr)` is called.
- An unhandled event is consumed and the current state's `update(nullptr)` is called.
- `pause()` and `resume()` control whether updates run.
- **`stop()` is provisional:** it currently marks the FSM as `STOPPED` without clearing queues, performing a final exit, or managing physical actuators. Its final semantics remain to be designed.

**Lifetime constraint:** `StateMachine` stores a `std::span` of states and a reference to the transition map. Those objects must outlive the machine.

## 4. Building the STM32 firmware

Requirements: CMake, Ninja, STM32 ARM GNU toolchain (`arm-none-eabi-gcc` / `arm-none-eabi-g++`), and the existing STM32 project files.

From the repository root:

```sh
cmake --preset Debug
cmake --build --preset Debug
```

In VS Code, you can instead use **CMake: Select Configure Preset -> Debug**, **CMake: Configure**, then **CMake: Build**.

The embedded build uses the toolchain configuration in `cmake/gcc-arm-none-eabi.cmake` and outputs to `build/Debug/`.

The FSM currently uses `std::span`, requiring **C++20**. It also uses C++ exceptions (`throw`), so ARM exception support must be enabled until error handling is refactored.

## 5. FSM unit tests Windows

The unit tests build the FSM sources into a **separate Windows executable**. They do not run on the STM32, do not need a connected board, and do not use the embedded `main.c`.

### Files

```text
MiniFactory/
├── CMakeLists.txt             # Firmware STM32
├── Core/App/FSM/             # FSM implementation
└── tests/
    ├── CMakeLists.txt        # Windows host tests
    └── test_statemachine.cpp # Test scenarios
```

**Note:** The `tests/` directory must exist locally and be committed separately if it is not yet present in the GitHub repository. Do not add `tests/test_statemachine.cpp` to the embedded executable target.

### Prerequisites

- CMake and Ninja.
- A **native Windows C++20 compiler**, such as MSVC.
- Windows SDK (including `rc.exe` and `mt.exe`).
- A **Developer Command Prompt for Visual Studio**, or a terminal with the equivalent build environment.

Check the tools:

```cmd
where cl
where rc
where mt
```

### Configure, build, run

From the repository root:

```cmd
cmake -S tests -B build/host-tests -G Ninja
cmake --build build/host-tests
ctest --test-dir build/host-tests --output-on-failure
```

To run the test executable directly and see its own output:

```cmd
build\host-tests\test_statemachine.exe
```

### What is tested?

The initial host tests cover constructor validation, initial start behavior, callback ordering, events without transitions, priority selection, FIFO ordering and wraparound, queue capacity, and basic lifecycle (`pause`, `resume`, `stop`).

**Why does CTest show `1/1`?** Because CTest registers one executable (`StateMachineTests`); that executable may contain multiple independent test scenarios.

**Last observed Windows run:** On 3 December 2026, the project was configured with MSVC, the test executable linked successfully and CTest reported `1/1 StateMachineTests Passed`. This only validates the scenarios executed by the tests, not the physical hardware or real-time behavior.

### Troubleshooting

| Symptom | Check |
| --- | --- |
| `No CMAKE_CXX_COMPILER` | Start a Developer Command Prompt with MSVC configured |
| `CMAKE_MT-NOTFOUND`, missing `rc` | Install/configure the Windows SDK; reopen the terminal |
| Missing `tests/CMakeLists.txt` | Put the host-test CMake file inside `tests/` |
| `std::span` not found | Select C++20 for both host tests and firmware |
| `exception handling disabled` | ARM firmware currently needs exceptions enabled, or a status-based refactor |
| Wrong compiler selected | Keep `build/Debug/` (ARM) and `build/host-tests/` (Windows) separate |

## 6. Roadmap

- [x] Create the STM32 / CubeMX / CMake project.
- [x] Implement the initial C++ FSM and prioritized event queues.
- [x] Build the STM32 firmware.
- [x] Compile and execute initial host-side FSM tests.
- [ ] Commit and maintain `tests/` in the repository (if still only local).
- [ ] Decide final `stop()` / restart / fault behavior.
- [ ] Replace or review exceptions and dynamic allocation for production firmware.
- [ ] Verify FSM interactions with FreeRTOS and interrupts.
- [ ] Finalize motors, drivers, power, protection and sensor wiring.
- [ ] Build and test the printed conveyor and dispensing mechanisms.
- [ ] Add hardware drivers and integration tests.
- [ ] Implement Raspberry Pi gateway, CAN and Modbus TCP.
- [ ] Integrate PLC supervision and a complete production sequence.

## 7. Electrical and operational safety

The hardware is an experimental prototype, **not** an industrially certified safety system. Do not expose mains terminals; use appropriate enclosures and protection. Motors must be powered through correctly rated drivers rather than STM32 GPIO pins. The current software `stop()` is **not** a safety-rated emergency stop.

---

This is a living README. Update hardware choices, build commands, diagrams, test results and the roadmap as MiniFactory evolves.
