// SPDX-License-Identifier: MIT
#pragma once

#include <string>

namespace zs {

// Best-guess primary LAN IPv4 address (prefers wlan*/eth* over other
// interfaces, skips loopback). Returns "127.0.0.1" if none is found.
std::string primaryIPv4();

} // namespace zs
