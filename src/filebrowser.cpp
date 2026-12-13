// SPDX-License-Identifier: MIT
#include "filebrowser.h"

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <string>

#include <fcntl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

namespace zs {

namespace {

void makeParentDirs(const std::string& path) {
    std::string dir;
    for (std::size_t i = 1; i < path.size(); ++i) {
        if (path[i] == '/') {
            dir = path.substr(0, i);
            ::mkdir(dir.c_str(), 0700);
        }
    }
}

} // namespace

pid_t startFilebrowser(const ServeOptions& options) {
    makeParentDirs(options.database);
    ::unlink(options.database.c_str()); // fresh DB -> deterministic no-auth setup

    const std::string portStr = std::to_string(options.port);

    pid_t pid = ::fork();
    if (pid < 0) {
        std::perror("zeroshare: fork");
        return -1;
    }

    if (pid == 0) {
        // Child: own session so the whole server can be signalled cleanly.
        ::setsid();

        int logFd = ::open(options.logFile.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (logFd < 0) {
            logFd = ::open("/dev/null", O_WRONLY);
        }
        if (logFd >= 0) {
            ::dup2(logFd, STDOUT_FILENO);
            ::dup2(logFd, STDERR_FILENO);
            if (logFd > STDERR_FILENO) {
                ::close(logFd);
            }
        }

        ::execl(options.binary.c_str(), "filebrowser", "--noauth", "-a", "0.0.0.0", "-p",
                portStr.c_str(), "-r", options.root.c_str(), "-d", options.database.c_str(),
                "--disableExec", static_cast<char*>(nullptr));
        // Only reached if exec failed.
        std::fprintf(stderr, "zeroshare: exec %s: %s\n", options.binary.c_str(), strerror(errno));
        ::_exit(127);
    }

    return pid;
}

bool filebrowserAlive(pid_t pid) {
    if (pid <= 0) {
        return false;
    }
    int status = 0;
    const pid_t r = ::waitpid(pid, &status, WNOHANG);
    return r == 0; // 0 => still running
}

void stopFilebrowser(pid_t pid) {
    if (pid <= 0) {
        return;
    }
    ::kill(pid, SIGTERM);

    const timespec step{0, 20 * 1000 * 1000}; // 20 ms
    for (int i = 0; i < 100; ++i) { // up to ~2 s for a graceful shutdown
        int status = 0;
        if (::waitpid(pid, &status, WNOHANG) != 0) {
            return;
        }
        ::nanosleep(&step, nullptr);
    }

    ::kill(pid, SIGKILL);
    int status = 0;
    ::waitpid(pid, &status, 0);
}

} // namespace zs
