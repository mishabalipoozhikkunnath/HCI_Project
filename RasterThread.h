#pragma once
#include <thread>
#include <mutex>
#include <vector>
#include <atomic>
#include <condition_variable>
#include <glad/glad.h>

class RasterThread {
public:
    int width = 160;
    int height = 120;
    std::vector<uint8_t> inputBuffer;
    std::vector<uint8_t> outputBuffer;
    std::mutex bufferMutex;
    std::atomic<bool> running{true};
    std::atomic<bool> newFrame{false};
    std::condition_variable cv;
    std::mutex cvMutex;
    std::thread worker;
    GLuint textureID = 0;

    RasterThread() {
        inputBuffer.resize(width * height * 3, 0);
        outputBuffer.resize(width * height * 3, 0);
        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
        worker = std::thread(&RasterThread::process, this);
    }

    ~RasterThread() {
        running = false;
        cv.notify_all();
        if (worker.joinable()) worker.join();
        glDeleteTextures(1, &textureID);
    }

    void pushFrame(const std::vector<uint8_t>& frame) {
        {
            std::lock_guard<std::mutex> lock(bufferMutex);
            inputBuffer = frame;
        }
        newFrame = true;
        cv.notify_one();
    }

    void uploadToGPU() {
        std::lock_guard<std::mutex> lock(bufferMutex);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, outputBuffer.data());
    }

private:
    void process() {
        while (running) {
            std::unique_lock<std::mutex> lock(cvMutex);
            cv.wait(lock, [this] { return newFrame.load() || !running.load(); });
            if (!running) break;
            newFrame = false;

            std::vector<uint8_t> local;
            {
                std::lock_guard<std::mutex> bufLock(bufferMutex);
                local = inputBuffer;
            }

            // Apply grayscale filter
            std::vector<uint8_t> result(width * height * 3);
            for (int i = 0; i < width * height; i++) {
                uint8_t r = local[i * 3 + 0];
                uint8_t g = local[i * 3 + 1];
                uint8_t b = local[i * 3 + 2];
                uint8_t gray = (uint8_t)(0.299f * r + 0.587f * g + 0.114f * b);
                result[i * 3 + 0] = gray;
                result[i * 3 + 1] = gray;
                result[i * 3 + 2] = gray;
            }

            {
                std::lock_guard<std::mutex> bufLock(bufferMutex);
                outputBuffer = result;
            }
        }
    }
};