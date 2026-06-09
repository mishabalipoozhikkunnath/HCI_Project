#pragma once
#ifdef __APPLE__
    #include <OpenAL/al.h>
    #include <OpenAL/alc.h>
#else
    #include <al.h>
    #include <alc.h>
#endif
#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <cstdint>
#include <glm/glm.hpp>

struct WAVHeader {
    char     riff[4];
    uint32_t fileSize;
    char     wave[4];
    char     fmt[4];
    uint32_t fmtSize;
    uint16_t audioFormat;
    uint16_t channels;
    uint32_t sampleRate;
    uint32_t byteRate;
    uint16_t blockAlign;
    uint16_t bitsPerSample;
    char     data[4];
    uint32_t dataSize;
};

class Audio {
public:
    ALCdevice*  device  = nullptr;
    ALCcontext* context = nullptr;

    Audio() {
        device = alcOpenDevice(nullptr);
        if (!device) { std::cerr << "Failed to open audio device" << std::endl; return; }
        context = alcCreateContext(device, nullptr);
        alcMakeContextCurrent(context);
        std::cout << "OpenAL initialized" << std::endl;
    }

    ~Audio() {
        alcMakeContextCurrent(nullptr);
        if (context) alcDestroyContext(context);
        if (device)  alcCloseDevice(device);
    }

    // Load a WAV file into an OpenAL buffer
    ALuint loadWAV(const std::string& path) {
        std::ifstream file(path, std::ios::binary);
        if (!file.is_open()) {
            std::cerr << "Failed to open WAV: " << path << std::endl;
            return 0;
        }

        WAVHeader header;
        file.read((char*)&header, sizeof(WAVHeader));

        std::vector<char> data(header.dataSize);
        file.read(data.data(), header.dataSize);

        ALenum format;
        if (header.channels == 1 && header.bitsPerSample == 8)  format = AL_FORMAT_MONO8;
        else if (header.channels == 1 && header.bitsPerSample == 16) format = AL_FORMAT_MONO16;
        else if (header.channels == 2 && header.bitsPerSample == 8)  format = AL_FORMAT_STEREO8;
        else format = AL_FORMAT_STEREO16;

        ALuint buffer;
        alGenBuffers(1, &buffer);
        alBufferData(buffer, format, data.data(), header.dataSize, header.sampleRate);
        return buffer;
    }

    // Create a positional audio source
    ALuint createSource(ALuint buffer, bool loop, float gain = 1.0f) {
        ALuint source;
        alGenSources(1, &source);
        alSourcei(source, AL_BUFFER, buffer);
        alSourcei(source, AL_LOOPING, loop ? AL_TRUE : AL_FALSE);
        alSourcef(source, AL_GAIN, gain);
        return source;
    }

    // Update listener position and orientation
    void updateListener(const glm::vec3& pos, const glm::vec3& front, const glm::vec3& up) {
        alListener3f(AL_POSITION, pos.x, pos.y, pos.z);
        alListener3f(AL_VELOCITY, 0, 0, 0);
        float orientation[6] = {
            front.x, front.y, front.z,
            up.x,    up.y,    up.z
        };
        alListenerfv(AL_ORIENTATION, orientation);
    }

    // Update a source position
    void updateSource(ALuint source, const glm::vec3& pos) {
        alSource3f(source, AL_POSITION, pos.x, pos.y, pos.z);
    }

    void playSource(ALuint source) {
        alSourcePlay(source);
    }

    void stopSource(ALuint source) {
        alSourceStop(source);
    }

    bool isPlaying(ALuint source) {
        ALint state;
        alGetSourcei(source, AL_SOURCE_STATE, &state);
        return state == AL_PLAYING;
    }
};