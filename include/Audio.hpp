#pragma once

#include <SDL3/SDL.h>
#include <vector>

class Audio
{
public:
    bool initialize();

    void submitSamples(
        const std::vector<float>& samples
    );

    void shutdown();

private:
    SDL_AudioStream* stream = nullptr;

    bool initialized = false;
};