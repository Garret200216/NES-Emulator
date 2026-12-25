#pragma once

#include <SDL3/SDL.h>
#include "PPU.hpp"
#include "Controller.hpp"

class Display
{
public:
    bool initialize();
    bool processEvents(Controller& controller);
    void render(const PPU& ppu);
    void shutdown();

private:
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    SDL_Texture* texture = nullptr;
};