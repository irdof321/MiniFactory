#ifndef STEPPER28BYJ48_HPP
#define STEPPER28BYJ48_HPP


#include <cstdint>
#include <array>
#include "gpio_pin.hpp"

enum class Direction {
    Forward,
    Reverse,
    None
};

using WritePinFn = void (*)(const GpioPin&, bool);

class StepperDriver {

    static constexpr std::array<std::array<bool, 4>, 8> halfStepSequence_{{
        {true,  false, false, false},
        {true,  true,  false, false},
        {false, true,  false, false},
        {false, true,  true,  false},
        {false, false, true,  false},
        {false, false, true,  true },
        {false, false, false, true },
        {true,  false, false, true }
    }};
    std::array<GpioPin, 4> gpio_map_;
    bool is_enable_ = false;
    Direction direction_ = Direction::Forward;
    std::uint8_t phaseIndex_ = 0;
    std::uint16_t stepCount_ = 0;
    uint32_t revolutionCount_ = 0;
    WritePinFn writePin_;


    public:
        StepperDriver(const std::array<GpioPin, 4>& gpio_map, WritePinFn writePin);
        void step();
        void setDirection(Direction direction);
        void enable();
        void disable();
};


#endif // STEPPER28BYJ48_HPP
