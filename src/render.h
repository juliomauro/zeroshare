// SPDX-License-Identifier: MIT
// Tiny software text + QR rendering on top of the framebuffer.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "framebuffer.h"

namespace zs {

constexpr int kGlyphW = 8;
constexpr int kGlyphH = 8;

// Draw an ASCII string with the embedded 8x8 bitmap font, integer-scaled.
void drawText(Framebuffer& fb, int x, int y, const std::string& text, uint32_t rgb, int scale = 1);

// Pixel width a string will occupy at the given scale.
int textWidth(const std::string& text, int scale = 1);

// An encoded QR code, ready to draw.
struct Qr {
    bool ok = false;
    int size = 0; // module count per side (without quiet zone)
    std::vector<uint8_t> modules; // size*size, 1 = dark
    bool at(int x, int y) const {
        if (x < 0 || y < 0 || x >= size || y >= size) {
            return false;
        }
        return modules[static_cast<std::size_t>(y) * size + x] != 0;
    }
};

Qr qrEncode(const std::string& data);

// Draw a QR code with a quiet zone, each module scaled to moduleSize pixels.
void drawQr(Framebuffer& fb, int x, int y, const Qr& qr, int moduleSize, uint32_t dark,
            uint32_t light, int quiet = 4);

} // namespace zs
