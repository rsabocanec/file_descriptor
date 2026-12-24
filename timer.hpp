/*
Copyright (c) 2026 robert.sabocanec@gmail.com

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#ifndef FD_TIMER_HPP
#define FD_TIMER_HPP

#pragma once

#include "descriptor.hpp"

#include <chrono>
#include <thread>
#include <future>
#include <mutex>
#include <tuple>
#include <utility>
#include <type_traits>
#include <optional>
#include <functional>

namespace fd {

// Helper method for invoking a method in the timer class
template <class Tuple, size_t... Indices>
inline void invoke(Tuple&& func_values, std::index_sequence<Indices...>) noexcept{
    std::invoke(std::move(std::get<Indices>(func_values))...);
}

enum class clock_type : int {
    clock_realtime = 0,
    clock_monotonic = 1,
    //clock_process_cputime_id = 2,
    //clock_thread_cputime_id = 3,
    //clock_monotonic_raw = 4,
    //clock_realtime_coarse = 5,
    //clock_monotonic_coarse = 6,
    clock_boottime = 7,
    clock_realtime_alarm = 8,
    clock_boottime_alarm = 9
    //clock_tai = 11
};

class timer : public descriptor {
protected:
    clock_type clock_type_{clock_type::clock_monotonic};
    mutable std::mutex wait_mutex_{};

    public:
    timer() noexcept {
        [[maybe_unused]] auto const result = create();
    }

    explicit timer(clock_type clock_type) noexcept
    : clock_type_(clock_type) {
        [[maybe_unused]] auto const result = create();
    }

    timer(const timer&) = delete;

    timer(timer&& other) noexcept
    : clock_type_(other.clock_type_) {
        const int32_t tmp = other.descriptor_.load();
        other.descriptor_ = -1;
        descriptor_ = tmp;

        clock_type_ = other.clock_type_;
    }

    timer& operator=(const timer&) = delete;

    timer& operator=(timer&& other) noexcept {
        if (this != &other) {
            const int32_t tmp = other.descriptor_.load();
            other.descriptor_ = -1;
            descriptor_ = tmp;

            clock_type_ = other.clock_type_;
        }

        return *this;
    }

    virtual ~timer() = default;

    template <typename Period>
    [[nodiscard]] std::error_code arm(duration<Period>&& interval) const noexcept {
        return arm(std::chrono::duration_cast<std::chrono::nanoseconds>(interval).count());
    }

    template <typename Period, typename Function, typename... Args>
    void arm(duration<Period>&& interval,
             std::promise<std::errc>&& promise,
             Function&& func, Args&&... args) const noexcept {
        if (descriptor_ == -1) {
            promise.set_value(std::errc::bad_file_descriptor);
        }
        else {
            if (auto const result = arm(std::forward<duration<Period>>(interval)); !result) {
                using tuple = std::tuple<std::decay_t<Function>, std::decay_t<Args>...>;
                auto decay_copied = std::make_unique<tuple>(std::forward<Function>(func), std::forward<Args>(args)...);

                std::thread([this](std::promise<std::errc>&& p, decltype(decay_copied)&& params) {
                    std::error_code thread_result{};

                    while (!disarmed()) {
                        thread_result = wait();
                        if (!thread_result) {
                            invoke<tuple>(tuple(*params), std::make_index_sequence<1 + sizeof...(Args)>{});
                        }
                        else {
                            break;
                        }
                    }

                    p.set_value(static_cast<std::errc>(thread_result.value()));
                }, std::forward<std::promise<std::errc>>(promise), std::move(decay_copied)).detach();
            }
            else {
                promise.set_value(static_cast<std::errc>(result.value()));
            }
        }
    }

    [[nodiscard]] std::error_code disarm() const noexcept;
    [[nodiscard]] bool disarmed() const noexcept;
    [[nodiscard]] std::error_code wait() const noexcept;

protected:
    [[nodiscard]] std::error_code create() noexcept final override;

    [[nodiscard]] std::error_code arm(int64_t nanoseconds) const noexcept;

    using timer_interval = std::tuple<int32_t, int32_t, int32_t, int32_t>;
    [[nodiscard]] virtual std::error_code timer_spec(int64_t nanoseconds, timer_interval &interval) const noexcept;
};

class deadline : public timer {
public:
    deadline() = default;

    explicit deadline(clock_type clock_type) noexcept
    : timer(clock_type) {
    }

    deadline(const deadline&) = delete;
    deadline(deadline&& other) = default;

    deadline& operator=(const deadline&) = delete;
    deadline& operator=(deadline&& other) = default;

    ~deadline() override = default;

protected:
    [[nodiscard]] std::error_code timer_spec(int64_t nanoseconds, timer_interval &interval) const noexcept final override;
};
}
#endif //FD_TIMER_HPP