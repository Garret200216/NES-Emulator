#include <iostream>
#include "Bus.hpp"

int main()
{
    Bus bus;

    bus.controller1.setButton(Controller::A, true);
    bus.controller1.setButton(Controller::Start, true);
    bus.controller1.setButton(Controller::Right, true);

    bus.cpuWrite(0x4016, 1);
    bus.cpuWrite(0x4016, 0);

    const char* names[8] =
    {
        "A",
        "B",
        "Select",
        "Start",
        "Up",
        "Down",
        "Left",
        "Right"
    };

    uint8_t expected[8] =
    {
        1, 0, 0, 1, 0, 0, 0, 1
    };

    bool passed = true;

    for (int i = 0; i < 8; i++)
    {
        uint8_t result = bus.cpuRead(0x4016) & 1;

        bool correct = result == expected[i];

        std::cout << names[i] << ": "
            << static_cast<int>(result)
            << (correct ? " PASS" : " FAIL")
            << "\n";

        if (!correct)
        {
            passed = false;
        }
    }

    bool extraRead = (bus.cpuRead(0x4016) & 1) == 1;

    std::cout << "Extra read: "
        << (extraRead ? "PASS" : "FAIL")
        << "\n";

    passed = passed && extraRead;

    std::cout << "\n"
        << (passed
            ? "ALL CONTROLLER TESTS PASSED"
            : "CONTROLLER TEST FAILED")
        << "\n";

    return passed ? 0 : 1;
}