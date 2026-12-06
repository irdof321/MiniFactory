#ifndef GPIO_PIN_HPP
#define GPIO_PIN_HPP

#include "stm32f4xx_hal.h"
#include <cstdint>

struct GpioPin
{
    GPIO_TypeDef* port;
    std::uint16_t pin;
};



#endif // GPIO_PIN_HPP
