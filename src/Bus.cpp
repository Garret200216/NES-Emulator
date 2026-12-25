#include "Bus.hpp"

void Bus::insertCartridge(Cartridge& cart)
{
    cartridge = &cart;
}

uint8_t Bus::cpuRead(uint16_t address)
{
    // Internal RAM and its mirrors.
    if (address <= 0x1FFF)
    {
        return ram[address & 0x07FF];
    }

    // PPU registers and their mirrors.
    if (address >= 0x2000 && address <= 0x3FFF)
    {
        if (ppu)
        {
            return ppu->cpuRead(address & 0x0007);
        }

        return 0;
    }

    // Controller 1.
    if (address == 0x4016)
    {
        return controller1.read();
    }

    // Controller 2.
    if (address == 0x4017)
    {
        return controller2.read();
    }

    if (address == 0x4015)
    {
        return apu ? apu->cpuRead(address) : 0;
    }

    // Mapper 0 cartridge ROM.
    if (address >= 0x8000 && cartridge != nullptr)
    {
        if (cartridge->mapperID == 0)
        {
            if (cartridge->prgROM.size() == 16384)
            {
                return cartridge->prgROM[
                    address & 0x3FFF
                ];
            }

            if (cartridge->prgROM.size() == 32768)
            {
                return cartridge->prgROM[
                    address & 0x7FFF
                ];
            }
        }
    }

    // Unimplemented hardware.
    return 0x00;
}

void Bus::cpuWrite(uint16_t address, uint8_t data)
{
    if ((address >= 0x4000 && address <= 0x4013) ||
        address == 0x4015 ||
        address == 0x4017)
    {
        if (apu)
        {
            apu->cpuWrite(address, data);
        }

        return;
    }

    if (address == 0x4016)
    {
        controller1.write(data);
        controller2.write(data);

        return;
    }

    if (address == 0x4014)
    {
        if (ppu)
        {
            uint16_t baseAddress =
                static_cast<uint16_t>(data << 8);

            for (uint16_t i = 0; i < 256; i++)
            {
                uint8_t value = cpuRead(
                    static_cast<uint16_t>(baseAddress + i)
                );

                ppu->cpuWrite(0x2004, value);
            }

            dmaPending = true;
        }

        return;
    }
    // Internal RAM and its mirrors.
    if (address <= 0x1FFF)
    {
        ram[address & 0x07FF] = data;
    }

    if (address >= 0x2000 && address <= 0x3FFF)
    {
        if (ppu)
        {
            ppu->cpuWrite(address & 0x0007, data);
        }

        return;
    }
}

void Bus::connectPPU(PPU& p)
{
    ppu = &p;
}


void Bus::connectAPU(APU& a)
{
    apu = &a;
}