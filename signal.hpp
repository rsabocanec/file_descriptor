/*
Copyright (c) 2025 robert.sabocanec@gmail.com

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#ifndef FD_SIGNAL_HPP
#define FD_SIGNAL_HPP

#pragma once

#include <atomic>
#include <vector>
#include <expected>
#include <system_error>

namespace fd {

enum class signal_type : int32_t {
    sighup    = 1,  // Hangup.
    sigint    = 2,  // Interactive attention signal.
    sigquit   = 3,  // Quit.
    sigill    = 4,  // Illegal instruction.
    sigtrap   = 5,  // Trace/breakpoint trap.
    sigabrt   = 6,  // Abnormal termination.
    sigbus    = 7,  // Bus error.
    sigfpe    = 8,  // Erroneous arithmetic operation.
    sigkill   = 9,  // Killed.
    sigusr1   = 10, // User-defined signal 1.
    sigsegv   = 11, // Invalid access to storage.
    sigusr2   = 12, // User-defined signal 2.
    sigpipe   = 13, // Broken pipe.
    sigalrm   = 14, // Alarm clock.
    sigterm   = 15, // Termination request.
    sigstklft = 16, // Stack fault (obsolete).
    sigchld   = 17, // Child terminated or stopped.
    sigcont   = 18, // Continue.
    sigstop   = 19, // Stop, unblockable.
    sigtstp   = 20, // Keyboard stop.
    sigttin   = 21, // Background read from control terminal.
    sigttou   = 22, // Background write to control terminal.
    sigurg    = 23, // Urgent data is available at a socket.
    sigxcpu   = 24, // CPU time limit exceeded.
    sigxfsz   = 25, // File size limit exceeded.
    sigvtalrm = 26, // Virtual timer expired.
    sigprof   = 27, // Profiling timer expired.
    sigwinch  = 28, // Window size change (4.3 BSD, Sun).
    sigpoll   = 29, // Pollable event occurred (System V).
    sigpwr    = 30, // Power failure imminent.
    sigsys    = 31  // Bad system call.
};

constexpr std::string_view signal_name(signal_type signal) noexcept {
    switch (signal) {
        case signal_type::sighup:    return "SIGHUP";
        case signal_type::sigint:    return "SIGINT";
        case signal_type::sigquit:   return "SIGQUIT";
        case signal_type::sigill:    return "SIGILL";
        case signal_type::sigtrap:   return "SIGTRAP";
        case signal_type::sigabrt:   return "SIGABRT";
        case signal_type::sigbus:    return "SIGBUS";
        case signal_type::sigfpe:    return "SIGFPE";
        case signal_type::sigkill:   return "SIGKILL";
        case signal_type::sigusr1:   return "SIGUSR1";
        case signal_type::sigsegv:   return "SIGSEGV";
        case signal_type::sigusr2:   return "SIGUSR2";
        case signal_type::sigpipe:   return "SIGPIPE";
        case signal_type::sigalrm:   return "SIGALRM";
        case signal_type::sigterm:   return "SIGTERM";
        case signal_type::sigstklft: return "SIGSTKFLT";
        case signal_type::sigchld:   return "SIGCHLD";
        case signal_type::sigcont:   return "SIGCONT";
        case signal_type::sigstop:   return "SIGSTOP";
        case signal_type::sigtstp:   return "SIGTSTP";
        case signal_type::sigttin:   return "SIGTTIN";
        case signal_type::sigttou:   return "SIGTTOU";
        case signal_type::sigurg:    return "SIGURG";
        case signal_type::sigxcpu:   return "SIGXCPU";
        case signal_type::sigxfsz:   return "SIGXFSZ";
        case signal_type::sigvtalrm: return "SIGVTALRM";
        case signal_type::sigprof:   return "SIGPROF";
        case signal_type::sigwinch:  return "SIGWINCH";
        case signal_type::sigpoll:   return "SIGPOLL";
        case signal_type::sigpwr:    return "SIGPWR";
        case signal_type::sigsys:    return "SIGSYS";
        default:                     return "UNKNOWN";
    }
}

constexpr signal_type from_string(std::string_view name) {
    if (name == "SIGHUP")    return signal_type::sighup;
    if (name == "SIGINT")    return signal_type::sigint;
    if (name == "SIGQUIT")   return signal_type::sigquit;
    if (name == "SIGILL")    return signal_type::sigill;
    if (name == "SIGTRAP")   return signal_type::sigtrap;
    if (name == "SIGABRT")   return signal_type::sigabrt;
    if (name == "SIGBUS")    return signal_type::sigbus;
    if (name == "SIGFPE")    return signal_type::sigfpe;
    if (name == "SIGKILL")   return signal_type::sigkill;
    if (name == "SIGUSR1")   return signal_type::sigusr1;
    if (name == "SIGSEGV")   return signal_type::sigsegv;
    if (name == "SIGUSR2")   return signal_type::sigusr2;
    if (name == "SIGPIPE")   return signal_type::sigpipe;
    if (name == "SIGALRM")   return signal_type::sigalrm;
    if (name == "SIGTERM")   return signal_type::sigterm;
    if (name == "SIGSTKFLT") return signal_type::sigstklft;
    if (name == "SIGCHLD")   return signal_type::sigchld;
    if (name == "SIGCONT")   return signal_type::sigcont;
    if (name == "SIGSTOP")   return signal_type::sigstop;
    if (name == "SIGTSTP")   return signal_type::sigtstp;
    if (name == "SIGTTIN")   return signal_type::sigttin;
    if (name == "SIGTTOU")   return signal_type::sigttou;
    if (name == "SIGURG")    return signal_type::sigurg;
    if (name == "SIGXCPU")   return signal_type::sigxcpu;
    if (name == "SIGXFSZ")   return signal_type::sigxfsz;
    if (name == "SIGVTALRM") return signal_type::sigvtalrm;
    if (name == "SIGPROF")   return signal_type::sigprof;
    if (name == "SIGWINCH")  return signal_type::sigwinch;
    if (name == "SIGPOLL")   return signal_type::sigpoll;
    if (name == "SIGPWR")    return signal_type::sigpwr;
    if (name == "SIGSYS")    return signal_type::sigsys;

    // Unknown signal
    throw std::system_error(std::make_error_code(std::errc::invalid_argument));
}

class signal {
    std::atomic<int32_t> descriptor_{-1};
    std::vector<signal_type> signals_{};
public:
    signal() = delete;
    explicit signal(std::vector<signal_type> signals, int32_t create_flags = 0) noexcept;

    explicit signal(std::initializer_list<signal_type> signals, int32_t create_flags = 0) noexcept
    : signal(std::vector<signal_type>(signals), create_flags) {}

    signal(const signal&) = delete;
    signal(signal&& other) noexcept;

    signal& operator=(const signal&) = delete;
    signal& operator=(signal&& other) noexcept;

    ~signal() {
        [[maybe_unused]] auto const result = close();
    }

    std::error_code modify(std::vector<signal_type> signals) noexcept;

    std::error_code modify(std::initializer_list<signal_type> signals) noexcept {
        return modify(std::vector<signal_type>(signals));
    }

    [[nodiscard]] bool valid() const noexcept {
        return descriptor_.load() != -1;
    }

    [[nodiscard]] std::error_code close() noexcept;

    [[nodiscard]] std::expected<signal_type, std::error_code> wait() const noexcept;
};
}
#endif // FD_SIGNAL_HPP
