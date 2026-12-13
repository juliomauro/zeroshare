// SPDX-License-Identifier: MIT
// Minimal evdev keypad reader: reports logical key presses for the UI.
#pragma once

#include <vector>

namespace zs {

// Logical keys the on-screen UI cares about.
enum class Key {
    None,  // nothing pending this poll
    Help,  // H  -> open the Help screen
    About, // A  -> open the About screen
    Back,  // Esc / ` / Backspace -> go back (or quit from Home)
    Quit,  // Q  -> quit from anywhere
};

class KeyWatcher {
public:
    KeyWatcher() = default;
    ~KeyWatcher();

    KeyWatcher(const KeyWatcher&) = delete;
    KeyWatcher& operator=(const KeyWatcher&) = delete;

    // Open every /dev/input/event* device that exposes a keyboard.
    void open();

    // Non-blocking: the next logical key press, or Key::None if none is pending.
    Key poll();

private:
    std::vector<int> fds_;
};

} // namespace zs
