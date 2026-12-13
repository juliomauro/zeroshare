// SPDX-License-Identifier: MIT
#include "framebuffer.h"

#include <cstdio>
#include <cstring>

#include <fcntl.h>
#include <linux/fb.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

namespace zs {

Framebuffer::~Framebuffer() {
    if (map_ && map_ != MAP_FAILED) {
        ::munmap(map_, mapLen_);
    }
    if (fd_ >= 0) {
        ::close(fd_);
    }
}

bool Framebuffer::open(const char* device) {
    fd_ = ::open(device, O_RDWR | O_CLOEXEC);
    if (fd_ < 0) {
        std::perror("zeroshare: open framebuffer");
        return false;
    }

    fb_var_screeninfo vinfo{};
    fb_fix_screeninfo finfo{};
    if (::ioctl(fd_, FBIOGET_VSCREENINFO, &vinfo) < 0 ||
        ::ioctl(fd_, FBIOGET_FSCREENINFO, &finfo) < 0) {
        std::perror("zeroshare: fbdev ioctl");
        ::close(fd_);
        fd_ = -1;
        return false;
    }

    width_ = static_cast<int>(vinfo.xres);
    height_ = static_cast<int>(vinfo.yres);
    bpp_ = static_cast<int>(vinfo.bits_per_pixel);
    lineLength_ = finfo.line_length;
    xOffset_ = vinfo.xoffset;
    yOffset_ = vinfo.yoffset;

    // Prefer the kernel-reported colour geometry; fall back to RGB565.
    if (vinfo.red.length && vinfo.green.length && vinfo.blue.length) {
        rOff_ = vinfo.red.offset;
        rLen_ = vinfo.red.length;
        gOff_ = vinfo.green.offset;
        gLen_ = vinfo.green.length;
        bOff_ = vinfo.blue.offset;
        bLen_ = vinfo.blue.length;
    }

    mapLen_ = finfo.smem_len ? finfo.smem_len : (lineLength_ * vinfo.yres_virtual);
    map_ = static_cast<uint8_t*>(
        ::mmap(nullptr, mapLen_, PROT_READ | PROT_WRITE, MAP_SHARED, fd_, 0));
    if (map_ == MAP_FAILED) {
        std::perror("zeroshare: mmap framebuffer");
        map_ = nullptr;
        ::close(fd_);
        fd_ = -1;
        return false;
    }

    back_.assign(static_cast<std::size_t>(width_) * height_, 0);
    return true;
}

uint32_t Framebuffer::pack(uint32_t rgb) const {
    const uint32_t r = (rgb >> 16) & 0xFF;
    const uint32_t g = (rgb >> 8) & 0xFF;
    const uint32_t b = rgb & 0xFF;
    const uint32_t rv = (r >> (8 - rLen_)) << rOff_;
    const uint32_t gv = (g >> (8 - gLen_)) << gOff_;
    const uint32_t bv = (b >> (8 - bLen_)) << bOff_;
    return rv | gv | bv;
}

void Framebuffer::clear(uint32_t rgb) {
    for (auto& px : back_) {
        px = rgb;
    }
}

void Framebuffer::put(int x, int y, uint32_t rgb) {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) {
        return;
    }
    back_[static_cast<std::size_t>(y) * width_ + x] = rgb;
}

void Framebuffer::fillRect(int x, int y, int w, int h, uint32_t rgb) {
    if (w <= 0 || h <= 0) {
        return;
    }
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w > width_ ? width_ : x + w;
    int y1 = y + h > height_ ? height_ : y + h;
    for (int yy = y0; yy < y1; ++yy) {
        uint32_t* row = &back_[static_cast<std::size_t>(yy) * width_];
        for (int xx = x0; xx < x1; ++xx) {
            row[xx] = rgb;
        }
    }
}

void Framebuffer::present() {
    if (!map_) {
        return;
    }
    const int bytes = bpp_ / 8;
    for (int y = 0; y < height_; ++y) {
        uint8_t* dst = map_ + static_cast<std::size_t>(y + yOffset_) * lineLength_ +
                       static_cast<std::size_t>(xOffset_) * bytes;
        const uint32_t* src = &back_[static_cast<std::size_t>(y) * width_];
        for (int x = 0; x < width_; ++x) {
            const uint32_t v = pack(src[x]);
            if (bytes == 2) {
                uint16_t p = static_cast<uint16_t>(v);
                std::memcpy(dst, &p, 2);
                dst += 2;
            } else if (bytes == 4) {
                std::memcpy(dst, &v, 4);
                dst += 4;
            } else { // 24bpp fallback
                dst[0] = static_cast<uint8_t>(v & 0xFF);
                dst[1] = static_cast<uint8_t>((v >> 8) & 0xFF);
                dst[2] = static_cast<uint8_t>((v >> 16) & 0xFF);
                dst += 3;
            }
        }
    }
}

} // namespace zs
