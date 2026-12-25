#include "Controller.hpp"

void Controller::setButton(Button button, bool pressed)
{
    if (pressed)
    {
        state |= button;
    }
    else
    {
        state &= ~button;
    }
}

void Controller::write(uint8_t data)
{
    bool newStrobe = (data & 0x01) != 0;

    if (newStrobe || strobe)
    {
        shiftRegister = state;
    }

    strobe = newStrobe;
}

uint8_t Controller::read()
{
    if (strobe)
    {
        return state & 0x01;
    }

    uint8_t result = shiftRegister & 0x01;

    shiftRegister >>= 1;

    shiftRegister |= 0x80;

    return result;
}