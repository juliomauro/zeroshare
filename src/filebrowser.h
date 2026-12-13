// SPDX-License-Identifier: MIT
// On-demand supervision of the bundled File Browser web server.
#pragma once

#include <string>

#include <sys/types.h>

namespace zs {

struct ServeOptions {
    std::string binary;   // path to the filebrowser executable
    std::string root;     // directory to serve
    std::string database; // BoltDB path (recreated fresh each launch)
    std::string logFile;  // where the server's stdout/stderr go
    int port = 8090;
};

// Fork+exec filebrowser in no-auth quick-setup mode. Returns the child pid,
// or -1 on failure. A stale database at options.database is removed first so
// the no-auth/root/port configuration is deterministic on every launch.
pid_t startFilebrowser(const ServeOptions& options);

// Send SIGTERM (then SIGKILL as a fallback) and reap the child.
void stopFilebrowser(pid_t pid);

// True if the child is still running.
bool filebrowserAlive(pid_t pid);

} // namespace zs
