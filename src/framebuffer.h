// SPDX-License-Identifier: MIT
// Minimal Linux fbdev writer for the CardputerZero display (/dev/fb0).
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace zs {

// Draws into an in-memory 0xRRGGBB backbuffer and blits it to the kernel
// framebuffer, converting to the device pixel format (RGB565 on the Zero;
// 32bpp is also handled) using the fbdev bitfield geometry.
class Framebuffer {
public:
    Framebuffer() = default;
    ~Framebuffer();

    Framebuffer(const Framebuffer&) = delete;
    Framebuffer& operator=(const Framebuffer&) = delete;

    bool open(const char* device = "/dev/fb0");
    bool isOpen() const { return fd_ >= 0; }

    int width() const { return width_; }
    int height() const { return height_; }

    void clear(uint32_t rgb);
    void put(int x, int y, uint32_t rgb);
    void fillRect(int x, int y, int w, int h, uint32_t rgb);

    // Push the backbuffer to the device.
    void present();

private:
    uint32_t pack(uint32_t rgb) const;

    int fd_ = -1;
    uint8_t* map_ = nullptr;
    std::size_t mapLen_ = 0;

    int width_ = 0;
    int height_ = 0;
    int bpp_ = 0;
    uint32_t lineLength_ = 0;
    uint32_t xOffset_ = 0;
    uint32_t yOffset_ = 0;

    uint32_t rOff_ = 11, rLen_ = 5;
    uint32_t gOff_ = 5, gLen_ = 6;
    uint32_t bOff_ = 0, bLen_ = 5;

    std::vector<uint32_t> back_;
};

} // namespace zs
