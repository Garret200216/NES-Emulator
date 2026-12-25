#pragma once

#include <cstdint>

class Controller
{
public:
    enum Button : uint8_t
    {
        A = 1 << 0,
        B = 1 << 1,
        Select = 1 << 2,
        Start = 1 << 3,
        Up = 1 << 4,
        Down = 1 << 5,
        Left = 1 << 6,
        Right = 1 << 7
    };

    void setButton(Button button, bool pressed);

    void write(uint8_t data);

    uint8_t read();

private:
    uint8_t state = 0;
    uint8_t shiftRegister = 0;

    bool strobe = false;
};