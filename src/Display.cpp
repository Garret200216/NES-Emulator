#include "Display.hpp"
#include <iostream>

bool Display::initialize()
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        std::cout << SDL_GetError() << "\n";
        return false;
    }

    window = SDL_CreateWindow(
        "NES Emulator",
        PPU::SCREEN_WIDTH * 3,
        PPU::SCREEN_HEIGHT * 3,
        0
    );

    if (!window)
    {
        std::cout << SDL_GetError() << "\n";
        shutdown();
        return false;
    }

    renderer = SDL_CreateRenderer(window, nullptr);

    if (!renderer)
    {
        std::cout << SDL_GetError() << "\n";
        shutdown();
        return false;
    }

    texture = SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_RGB24,
        SDL_TEXTUREACCESS_STREAMING,
        PPU::SCREEN_WIDTH,
        PPU::SCREEN_HEIGHT
    );

    if (!texture)
    {
        std::cout << SDL_GetError() << "\n";
        shutdown();
        return false;
    }

    SDL_SetTextureScaleMode(
        texture,
        SDL_SCALEMODE_NEAREST
    );

    return true;
}

bool Display::processEvents(Controller& controller)
{
    SDL_Event event;

    while (SDL_PollEvent(&event))
    {
        if (event.type == SDL_EVENT_QUIT)
            return false;
    }

    const bool* keys = SDL_GetKeyboardState(nullptr);

    controller.setButton(
        Controller::A, keys[SDL_SCANCODE_Z]);

    controller.setButton(
        Controller::B, keys[SDL_SCANCODE_X]);

    controller.setButton(
        Controller::Select, keys[SDL_SCANCODE_RSHIFT]);

    controller.setButton(
        Controller::Start, keys[SDL_SCANCODE_RETURN]);

    controller.setButton(
        Controller::Up, keys[SDL_SCANCODE_UP]);

    controller.setButton(
        Controller::Down, keys[SDL_SCANCODE_DOWN]);

    controller.setButton(
        Controller::Left, keys[SDL_SCANCODE_LEFT]);

    controller.setButton(
        Controller::Right, keys[SDL_SCANCODE_RIGHT]);

    return true;
}

void Display::render(const PPU& ppu)
{
    static_assert(sizeof(RGB) == 3);

    SDL_UpdateTexture(
        texture,
        nullptr,
        ppu.framebuffer.data(),
        PPU::SCREEN_WIDTH * sizeof(RGB)
    );

    SDL_RenderClear(renderer);

    SDL_RenderTexture(
        renderer,
        texture,
        nullptr,
        nullptr
    );

    SDL_RenderPresent(renderer);
}

void Display::shutdown()
{
    if (texture)
        SDL_DestroyTexture(texture);

    if (renderer)
        SDL_DestroyRenderer(renderer);

    if (window)
        SDL_DestroyWindow(window);

    texture = nullptr;
    renderer = nullptr;
    window = nullptr;

    SDL_Quit();
}