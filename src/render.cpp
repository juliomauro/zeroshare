// SPDX-License-Identifier: MIT
#include "render.h"

#include "font8x8_basic.h"

extern "C" {
#include "qrcodegen.h"
}

namespace zs {

void drawText(Framebuffer& fb, int x, int y, const std::string& text, uint32_t rgb, int scale) {
    if (scale < 1) {
        scale = 1;
    }
    int cx = x;
    for (unsigned char c : text) {
        if (c >= 128) {
            c = '?';
        }
        const char* glyph = font8x8_basic[c];
        for (int row = 0; row < kGlyphH; ++row) {
            const unsigned char bits = static_cast<unsigned char>(glyph[row]);
            for (int col = 0; col < kGlyphW; ++col) {
                if (bits & (1u << col)) {
                    fb.fillRect(cx + col * scale, y + row * scale, scale, scale, rgb);
                }
            }
        }
        cx += kGlyphW * scale;
    }
}

int textWidth(const std::string& text, int scale) {
    if (scale < 1) {
        scale = 1;
    }
    return static_cast<int>(text.size()) * kGlyphW * scale;
}

Qr qrEncode(const std::string& data) {
    Qr out;
    std::vector<uint8_t> qrbuf(qrcodegen_BUFFER_LEN_MAX);
    std::vector<uint8_t> tmpbuf(qrcodegen_BUFFER_LEN_MAX);
    const bool ok = qrcodegen_encodeText(data.c_str(), tmpbuf.data(), qrbuf.data(),
                                         qrcodegen_Ecc_MEDIUM, qrcodegen_VERSION_MIN,
                                         qrcodegen_VERSION_MAX, qrcodegen_Mask_AUTO, true);
    if (!ok) {
        return out;
    }
    const int n = qrcodegen_getSize(qrbuf.data());
    out.ok = true;
    out.size = n;
    out.modules.resize(static_cast<std::size_t>(n) * n);
    for (int y = 0; y < n; ++y) {
        for (int x = 0; x < n; ++x) {
            out.modules[static_cast<std::size_t>(y) * n + x] =
                qrcodegen_getModule(qrbuf.data(), x, y) ? 1 : 0;
        }
    }
    return out;
}

void drawQr(Framebuffer& fb, int x, int y, const Qr& qr, int moduleSize, uint32_t dark,
            uint32_t light, int quiet) {
    if (!qr.ok || moduleSize < 1) {
        return;
    }
    const int full = (qr.size + 2 * quiet) * moduleSize;
    fb.fillRect(x, y, full, full, light);
    for (int yy = 0; yy < qr.size; ++yy) {
        for (int xx = 0; xx < qr.size; ++xx) {
            if (qr.at(xx, yy)) {
                fb.fillRect(x + (xx + quiet) * moduleSize, y + (yy + quiet) * moduleSize,
                            moduleSize, moduleSize, dark);
            }
        }
    }
}

} // namespace zs
