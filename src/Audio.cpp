#include "Audio.hpp"
#include <iostream>

bool Audio::initialize()
{
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
    {
        std::cerr << "Audio initialization failed: "
            << SDL_GetError() << "\n";

        return false;
    }

    initialized = true;

    SDL_AudioSpec spec{};

    spec.format = SDL_AUDIO_F32;
    spec.channels = 1;
    spec.freq = 48000;

    stream = SDL_OpenAudioDeviceStream(
        SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
        &spec,
        nullptr,
        nullptr
    );

    if (!stream)
    {
        std::cerr << "Audio stream creation failed: "
            << SDL_GetError() << "\n";

        shutdown();

        return false;
    }

    if (!SDL_ResumeAudioStreamDevice(stream))
    {
        std::cerr << "Audio playback failed: "
            << SDL_GetError() << "\n";

        shutdown();

        return false;
    }

    std::cout << "Audio initialized successfully\n";
    std::cout << "Sample rate: 48000 Hz\n";
    std::cout << "Channels: Mono\n";
    std::cout << "Format: 32-bit float\n";

    return true;
}

void Audio::submitSamples(
    const std::vector<float>& samples)
{
    if (!stream || samples.empty())
    {
        return;
    }

    int bytes = static_cast<int>(
        samples.size() * sizeof(float)
        );

    if (!SDL_PutAudioStreamData(
        stream,
        samples.data(),
        bytes))
    {
        std::cerr << "Audio submission failed: "
            << SDL_GetError() << "\n";
    }
}

void Audio::shutdown()
{
    if (stream)
    {
        SDL_DestroyAudioStream(stream);

        stream = nullptr;
    }

    if (initialized)
    {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);

        initialized = false;
    }
}