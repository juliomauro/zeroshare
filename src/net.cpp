// SPDX-License-Identifier: MIT
#include "net.h"

#include <cstring>

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/socket.h>

namespace zs {

namespace {
int score(const char* name) {
    if (std::strncmp(name, "wl", 2) == 0) {
        return 3; // wireless (usual for the Zero)
    }
    if (std::strncmp(name, "en", 2) == 0 || std::strncmp(name, "eth", 3) == 0) {
        return 2; // wired
    }
    return 1; // anything else routable
}
} // namespace

std::string primaryIPv4() {
    ifaddrs* ifaddr = nullptr;
    if (getifaddrs(&ifaddr) != 0) {
        return "127.0.0.1";
    }

    std::string best;
    int bestScore = 0;
    for (ifaddrs* ifa = ifaddr; ifa != nullptr; ifa = ifa->ifa_next) {
        if (ifa->ifa_addr == nullptr || ifa->ifa_addr->sa_family != AF_INET) {
            continue;
        }
        if (!(ifa->ifa_flags & IFF_UP) || (ifa->ifa_flags & IFF_LOOPBACK)) {
            continue;
        }
        auto* sin = reinterpret_cast<sockaddr_in*>(ifa->ifa_addr);
        char buf[INET_ADDRSTRLEN] = {0};
        if (!inet_ntop(AF_INET, &sin->sin_addr, buf, sizeof(buf))) {
            continue;
        }
        const int s = score(ifa->ifa_name);
        if (s > bestScore) {
            bestScore = s;
            best = buf;
        }
    }

    freeifaddrs(ifaddr);
    return best.empty() ? "127.0.0.1" : best;
}

} // namespace zs
