/*
Copyright (c) 2025 robert.sabocanec@gmail.com

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#ifndef FD_EVENT_HPP
#define FD_EVENT_HPP

#pragma once

#include <atomic>
#include <expected>
#include <system_error>

namespace fd {
struct event_flags {
    static constexpr int32_t semaphore = 00000001;
    static constexpr int32_t nonblocking = 00004000;
    static constexpr int32_t close_on_exec = 02000000;
};

class event {
    std::atomic_int32_t descriptor_{-1};
public:
    explicit event(uint64_t initial_value, int32_t flags) {
        [[maybe_unused]] auto const result = create(initial_value, flags);
    }

    explicit event(int32_t flags) : event(0, flags) {}

    event() : event(0, 0) {}

    event(const event&) = delete;
    event(event&& other) noexcept {
        auto const tmp = other.descriptor_.load();
        other.descriptor_.store(-1);
        descriptor_.store(tmp);
    }

    event& operator=(const event&) = delete;
    event& operator=(event&& other) noexcept {
        if (this != &other) {
            auto tmp = other.descriptor_.load();
            other.descriptor_.store(-1);
            descriptor_.store(tmp);
        }

        return *this;
    }

    ~event() {
        [[maybe_unused]] auto const result = close();
    }

    [[nodiscard]] std::error_code close() noexcept;

    [[nodiscard]] std::error_code get(uint64_t &value) const noexcept;
    [[nodiscard]] std::error_code put(uint64_t value) const noexcept;

protected:
    [[nodiscard]] std::error_code create(uint64_t initial_value, int32_t flags);
};
}
#endif // FD_EVENT_HPP
