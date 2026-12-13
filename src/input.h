// SPDX-License-Identifier: MIT
// Minimal evdev keypad reader: tells us when the user asks to quit.
#pragma once

#include <vector>

namespace zs {

class QuitWatcher {
public:
    QuitWatcher() = default;
    ~QuitWatcher();

    QuitWatcher(const QuitWatcher&) = delete;
    QuitWatcher& operator=(const QuitWatcher&) = delete;

    // Open every /dev/input/event* device that exposes a keyboard.
    void open();

    // Non-blocking: true once a quit key (Esc / ` / q / Backspace) is pressed.
    bool quitRequested();

private:
    std::vector<int> fds_;
};

} // namespace zs
