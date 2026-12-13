// SPDX-License-Identifier: MIT
#include "input.h"

#include <cstdint>
#include <cstring>
#include <string>

#include <dirent.h>
#include <fcntl.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace zs {

namespace {

bool hasKeyboard(int fd) {
    unsigned long bits[(KEY_MAX / (sizeof(unsigned long) * 8)) + 1] = {0};
    if (::ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(bits)), bits) < 0) {
        return false;
    }
    auto has = [&](int code) {
        const int per = static_cast<int>(sizeof(unsigned long) * 8);
        return (bits[code / per] & (1UL << (code % per))) != 0;
    };
    return has(KEY_ESC) || has(KEY_GRAVE) || has(KEY_Q) || has(KEY_ENTER);
}

// Map a raw evdev key code to a logical UI key (Key::None if we ignore it).
Key logicalKey(uint16_t code) {
    switch (code) {
        case KEY_H:
            return Key::Help;
        case KEY_A:
            return Key::About;
        case KEY_Q:
            return Key::Quit;
        case KEY_ESC:
        case KEY_GRAVE:
        case KEY_BACKSPACE:
            return Key::Back;
        default:
            return Key::None;
    }
}

} // namespace

KeyWatcher::~KeyWatcher() {
    for (int fd : fds_) {
        if (fd >= 0) {
            ::close(fd);
        }
    }
}

void KeyWatcher::open() {
    DIR* dir = ::opendir("/dev/input");
    if (!dir) {
        return;
    }
    while (dirent* entry = ::readdir(dir)) {
        if (std::strncmp(entry->d_name, "event", 5) != 0) {
            continue;
        }
        std::string path = "/dev/input/";
        path += entry->d_name;
        const int fd = ::open(path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) {
            continue;
        }
        if (hasKeyboard(fd)) {
            fds_.push_back(fd);
        } else {
            ::close(fd);
        }
    }
    ::closedir(dir);
}

Key KeyWatcher::poll() {
    input_event ev{};
    for (int fd : fds_) {
        while (::read(fd, &ev, sizeof(ev)) == static_cast<ssize_t>(sizeof(ev))) {
            if (ev.type == EV_KEY && ev.value == 1) {
                const Key k = logicalKey(ev.code);
                if (k != Key::None) {
                    return k;
                }
            }
        }
    }
    return Key::None;
}

} // namespace zs
