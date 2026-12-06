#include "stepper28byj48.hpp"
#include <cstddef>
#include <stdexcept>


StepperDriver::StepperDriver(const std::array<GpioPin, 4>& gpio_map, WritePinFn writePin)
    : gpio_map_(gpio_map), writePin_(writePin)
{
    for (const auto& gpio : gpio_map_) {
        if (gpio.port == nullptr) {
            throw std::invalid_argument("Stepper GPIO port cannot be nullptr");
        }
    }
    if (writePin_ == nullptr) {
        throw std::invalid_argument("Stepper write pin function cannot be nullptr");
    }
}

void StepperDriver::step()
{
    if (is_enable_) {
        if (direction_ == Direction::Forward) {
            phaseIndex_ = (phaseIndex_ + 1) % 8;
        }else if (direction_ == Direction::Reverse) {
            phaseIndex_ = (phaseIndex_ + 7) % 8;
        }
        for (std::size_t i = 0; i < 4; ++i)
        {            
            writePin_(
                gpio_map_[i],
                halfStepSequence_[phaseIndex_][i] 
            );
        }
    }
}

void StepperDriver::enable()
{
    for (std::size_t i = 0; i < 4; ++i)
    {            
        writePin_(
            gpio_map_[i],
            halfStepSequence_[phaseIndex_][i] 
        );
    }
    is_enable_ = true;
}

void StepperDriver::disable()
{
    for (std::size_t i = 0; i < 4; ++i)
    {            
        writePin_(
            gpio_map_[i],
            false
        );
    }   
    is_enable_ = false; 
}

void StepperDriver::setDirection(Direction direction)
{
    direction_ = direction;
}