#pragma once
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <vector>
#include <string>
#include <iostream>
#include <cstdint>
#include "stb_image_write.h"

class ScreenshotThread {
public:
    std::thread worker;
    std::mutex mutex;
    std::condition_variable cv;
    std::atomic<bool> running{true};
    std::atomic<bool> hasWork{false};

    std::vector<uint8_t> buffer;
    int width = 0, height = 0;
    std::string filename;

    ScreenshotThread() {
        worker = std::thread(&ScreenshotThread::run, this);
    }

    ~ScreenshotThread() {
        running = false;
        cv.notify_all();
        if (worker.joinable())
            worker.join();
    }

    // Called from main thread — hands pixel data to worker
    void capture(std::vector<uint8_t> pixels, int w, int h, const std::string& path) {
        std::lock_guard<std::mutex> lock(mutex);
        buffer   = std::move(pixels);
        width    = w;
        height   = h;
        filename = path;
        hasWork  = true;
        cv.notify_one();
    }

private:
    void run() {
        while (running) {
            std::unique_lock<std::mutex> lock(mutex);
            cv.wait(lock, [this] { return hasWork.load() || !running.load(); });

            if (!running) break;
            if (!hasWork)  continue;

            // Flip image vertically (OpenGL reads bottom-up)
            std::vector<uint8_t> flipped(buffer.size());
            int stride = width * 3;
            for (int y = 0; y < height; y++) {
                memcpy(flipped.data() + y * stride,
                       buffer.data() + (height - 1 - y) * stride,
                       stride);
            }

            // Save PNG on background thread
            stbi_write_png(filename.c_str(), width, height, 3,
                           flipped.data(), stride);

            std::cout << "Screenshot saved: " << filename << std::endl;
            hasWork = false;
        }
    }
};