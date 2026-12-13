// SPDX-License-Identifier: MIT
//
// ZeroShare - on-demand local-network file share for the M5Stack Cardputer Zero.
//
// While this on-screen app is open it runs a bundled File Browser web server
// (no login) over the local network, showing the URL and a QR code on the LCD.
// Closing the app (Esc / ` / q, or SIGTERM from the launcher) stops the server.

#include <atomic>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <string>

#include <pwd.h>
#include <time.h>
#include <unistd.h>

#include "config.h"
#include "filebrowser.h"
#include "framebuffer.h"
#include "input.h"
#include "net.h"
#include "render.h"

#ifndef ZS_VERSION
#define ZS_VERSION "0.0.0"
#endif
#ifndef ZS_FB_BIN
#define ZS_FB_BIN "/usr/lib/zeroshare/filebrowser"
#endif

namespace {

std::atomic<bool> g_quit{false};
void onSignal(int) { g_quit.store(true); }

std::string homeDir() {
    if (const char* h = std::getenv("HOME"); h && *h) {
        return h;
    }
    if (const passwd* pw = ::getpwuid(::getuid())) {
        return pw->pw_dir;
    }
    return "/root";
}

// Expand a leading "~" and treat empty/"~" as the home directory.
std::string resolveRoot(const std::string& configured, const std::string& home) {
    if (configured.empty() || configured == "~") {
        return home;
    }
    if (configured.rfind("~/", 0) == 0) {
        return home + configured.substr(1);
    }
    return configured;
}

std::string envOr(const char* name, const std::string& fallback) {
    const char* v = std::getenv(name);
    return (v && *v) ? std::string(v) : fallback;
}

// Brand palette (0xRRGGBB).
constexpr uint32_t kBg = 0x0E1621;
constexpr uint32_t kPanel = 0x16232F;
constexpr uint32_t kWhite = 0xFFFFFF;
constexpr uint32_t kGreen = 0x2FE07A;
constexpr uint32_t kCyan = 0x30B7E0;
constexpr uint32_t kGray = 0x8A97A6;

void renderScreen(zs::Framebuffer& fb, const std::string& url, const zs::Qr& qr) {
    const int W = fb.width();
    fb.clear(kBg);
    fb.fillRect(0, 0, W, 3, kGreen);

    // Wordmark: "Zero" (white) + "Share" (green), scale 2.
    const int titleX = 12, titleY = 10;
    zs::drawText(fb, titleX, titleY, "Zero", kWhite, 2);
    zs::drawText(fb, titleX + zs::textWidth("Zero", 2), titleY, "Share", kGreen, 2);

    zs::drawText(fb, 12, 31, "Local network file share", kGray, 1);

    // URL panel.
    fb.fillRect(10, 44, W - 20, 15, kPanel);
    zs::drawText(fb, 15, 47, url, kCyan, 1);

    // QR on the left.
    const int qx = 14, qy = 70;
    int module = 2;
    if (qr.ok) {
        const int box = 96;
        module = box / (qr.size + 8);
        if (module < 2) {
            module = 2;
        }
        zs::drawQr(fb, qx, qy, qr, module, 0x000000, kWhite, 4);
    }
    const int qrEnd = qr.ok ? qx + (qr.size + 8) * module : qx + 80;

    // Right-hand hints.
    const int rx = qrEnd + 12;
    zs::drawText(fb, rx, 74, "Scan the QR", kWhite, 1);
    zs::drawText(fb, rx, 90, "or open the", kGray, 1);
    zs::drawText(fb, rx, 102, "URL above in", kGray, 1);
    zs::drawText(fb, rx, 114, "a browser.", kGray, 1);

    // Bottom navigation bar.
    zs::drawText(fb, 12, 160, "H", kGreen, 1);
    zs::drawText(fb, 24, 160, "Help", kGray, 1);
    zs::drawText(fb, 72, 160, "A", kGreen, 1);
    zs::drawText(fb, 84, 160, "About", kGray, 1);
    zs::drawText(fb, 140, 160, "ESC", kGreen, 1);
    zs::drawText(fb, 172, 160, "Stop", kGray, 1);
    zs::drawText(fb, W - zs::textWidth("v" ZS_VERSION, 1) - 6, 160, "v" ZS_VERSION, kGray, 1);

    fb.present();
}

// Shared header for the Help / About sub-screens: green bar + title.
void drawHeader(zs::Framebuffer& fb, const char* title) {
    fb.clear(kBg);
    fb.fillRect(0, 0, fb.width(), 3, kGreen);
    zs::drawText(fb, 12, 10, title, kWhite, 2);
    const int sub = 12 + zs::textWidth(title, 2) + 8;
    zs::drawText(fb, sub, 16, "ZeroShare", kGray, 1);
}

// Draw successive left-aligned lines; a line prefixed with '>' is an accent row.
void drawLines(zs::Framebuffer& fb, int x, int y0, int step, const char* const* lines,
               int count) {
    int y = y0;
    for (int i = 0; i < count; ++i) {
        const char* line = lines[i];
        if (line[0] == '\0') {
            y += step / 2; // blank spacer line
            continue;
        }
        if (line[0] == '>') {
            zs::drawText(fb, x, y, line + 1, kGreen, 1);
        } else {
            zs::drawText(fb, x, y, line, kGray, 1);
        }
        y += step;
    }
}

void renderHelp(zs::Framebuffer& fb) {
    drawHeader(fb, "Help");
    static const char* const lines[] = {
        ">1. Scan the QR code, or type the",
        "   printed URL on your phone or PC.",
        ">2. A web file manager opens in",
        "   the browser (no login needed).",
        ">3. Browse, download and upload",
        "   files, then close when done.",
        "",
        "Serves your home folder by default.",
        "Use only on networks you trust.",
    };
    drawLines(fb, 12, 40, 13, lines, sizeof(lines) / sizeof(lines[0]));
    zs::drawText(fb, 12, 160, "ESC", kGreen, 1);
    zs::drawText(fb, 44, 160, "Back", kGray, 1);
    fb.present();
}

void renderAbout(zs::Framebuffer& fb) {
    drawHeader(fb, "About");
    static const char* const lines[] = {
        ">ZeroShare v" ZS_VERSION,
        "On-demand LAN file share for the",
        "M5Stack Cardputer Zero.",
        "",
        "Author:  Oruam Oliuj",
        "License: MIT",
        "",
        ">Built on",
        "File Browser (MIT)",
        "Nayuki QR generator (MIT)",
        "font8x8 (public domain)",
    };
    drawLines(fb, 12, 40, 11, lines, sizeof(lines) / sizeof(lines[0]));
    zs::drawText(fb, 12, 160, "ESC", kGreen, 1);
    zs::drawText(fb, 44, 160, "Back", kGray, 1);
    fb.present();
}

enum class Screen { Home, Help, About };

} // namespace

int main() {
    struct sigaction sa{};
    sa.sa_handler = onSignal;
    ::sigaction(SIGTERM, &sa, nullptr);
    ::sigaction(SIGINT, &sa, nullptr);
    ::signal(SIGCHLD, SIG_DFL);

    const zs::Config cfg = zs::loadConfig();
    const std::string home = homeDir();

    zs::ServeOptions opt;
    opt.binary = envOr("ZEROSHARE_FB", ZS_FB_BIN);
    opt.root = resolveRoot(envOr("ZEROSHARE_ROOT", cfg.root), home);
    opt.port = std::atoi(envOr("ZEROSHARE_PORT", std::to_string(cfg.port)).c_str());
    if (opt.port <= 0 || opt.port >= 65536) {
        opt.port = 8090;
    }
    opt.database = home + "/.cache/zeroshare/fb.db";
    opt.logFile = home + "/.cache/zeroshare/filebrowser.log";

    const std::string ip = zs::primaryIPv4();
    const std::string url = "http://" + ip + ":" + std::to_string(opt.port);

    const pid_t server = zs::startFilebrowser(opt);
    if (server < 0) {
        std::fprintf(stderr, "zeroshare: failed to start the file server\n");
        return 1;
    }
    std::printf("ZeroShare serving %s at %s\n", opt.root.c_str(), url.c_str());

    const zs::Qr qr = zs::qrEncode(url);

    zs::Framebuffer fb;
    const bool haveScreen = fb.open("/dev/fb0");
    if (!haveScreen) {
        std::fprintf(stderr, "zeroshare: no framebuffer; serving headless\n");
    }

    zs::KeyWatcher keys;
    keys.open();

    Screen screen = Screen::Home;
    bool dirty = true; // force the first render

    const timespec tick{0, 60 * 1000 * 1000}; // 60 ms
    while (!g_quit.load()) {
        switch (keys.poll()) {
            case zs::Key::Quit:
                g_quit.store(true);
                break;
            case zs::Key::Back:
                if (screen == Screen::Home) {
                    g_quit.store(true);
                } else {
                    screen = Screen::Home;
                    dirty = true;
                }
                break;
            case zs::Key::Help:
                if (screen != Screen::Help) {
                    screen = Screen::Help;
                    dirty = true;
                }
                break;
            case zs::Key::About:
                if (screen != Screen::About) {
                    screen = Screen::About;
                    dirty = true;
                }
                break;
            case zs::Key::None:
                break;
        }
        if (g_quit.load()) {
            break;
        }
        if (!zs::filebrowserAlive(server)) {
            break; // server exited on its own
        }
        if (dirty && haveScreen) {
            switch (screen) {
                case Screen::Home:
                    renderScreen(fb, url, qr);
                    break;
                case Screen::Help:
                    renderHelp(fb);
                    break;
                case Screen::About:
                    renderAbout(fb);
                    break;
            }
            dirty = false;
        }
        ::nanosleep(&tick, nullptr);
    }

    zs::stopFilebrowser(server);

    if (haveScreen) {
        fb.clear(0x000000);
        fb.present();
    }
    return 0;
}
