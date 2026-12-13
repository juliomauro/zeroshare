// SPDX-License-Identifier: MIT
#include "config.h"

#include <cstdlib>
#include <fstream>
#include <string>

namespace zs {

namespace {
std::string trim(const std::string& s) {
    const char* ws = " \t\r\n";
    const auto b = s.find_first_not_of(ws);
    if (b == std::string::npos) {
        return "";
    }
    const auto e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}
} // namespace

Config loadConfig(const std::string& path) {
    Config cfg;
    std::ifstream in(path);
    if (!in) {
        return cfg;
    }

    std::string line;
    while (std::getline(in, line)) {
        const std::string t = trim(line);
        if (t.empty() || t[0] == '#' || t[0] == ';' || t[0] == '[') {
            continue;
        }
        const auto eq = t.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        const std::string key = trim(t.substr(0, eq));
        const std::string val = trim(t.substr(eq + 1));
        if (key == "port") {
            const int p = std::atoi(val.c_str());
            if (p > 0 && p < 65536) {
                cfg.port = p;
            }
        } else if (key == "root") {
            cfg.root = val;
        }
    }
    return cfg;
}

} // namespace zs
