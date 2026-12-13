// SPDX-License-Identifier: MIT
#pragma once

#include <string>

namespace zs {

struct Config {
    int port = 8090;
    std::string root; // empty or "~" => the logged-in user's home
};

// Parse a tiny "key=value" INI (section headers and # comments ignored).
// Missing file or keys keep the defaults.
Config loadConfig(const std::string& path = "/etc/zeroshare.conf");

} // namespace zs
