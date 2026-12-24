/*
Copyright (c) 2025 robert.sabocanec@gmail.com

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#ifndef FD_DESCRIPTOR_HPP
#define FD_DESCRIPTOR_HPP

#pragma once

#include <chrono>
#include <atomic>
#include <span>
#include <deque>
#include <optional>
#include <string_view>
#include <iterator>
#include <concepts>
#include <expected>
#include <system_error>
#include <source_location>

#include <cstdint>


namespace fd {

template<typename T>
concept contiguous_container = std::contiguous_iterator<typename T::iterator>;

template <typename Period>
using duration = std::chrono::duration<int64_t, Period>;

struct polled_state {
    bool has_something_to_read_{};
    bool has_something_to_write_{};
    bool has_error_{};
    bool has_hangup_{};
    bool has_peer_closed_{};
    bool has_invalid_request_{};
    bool has_exception_{};

    bool has_something_to_read() const noexcept {
        return has_something_to_read_;
    }

    bool has_something_to_write() const noexcept {
        return has_something_to_write_;
    }

    bool has_error() const noexcept {
        return has_error_;
    }

    bool has_hangup() const noexcept {
        return has_hangup_;
    }

    bool has_peer_closed() const noexcept {
        return has_peer_closed_;
    }

    bool has_invalid_request() const noexcept {
        return has_invalid_request_;
    }

    bool has_exception() const noexcept {
        return has_exception_;
    }

    void set_state(int16_t revents) noexcept;
};

using expected_result = std::expected<int32_t, std::error_code>;

class descriptor {
protected:
    std::atomic<int32_t> descriptor_{-1};

public:
    descriptor() = default;
    explicit descriptor(int descriptor) : descriptor_(descriptor) {}

    descriptor(const descriptor&) = delete;
    descriptor(descriptor&& other) noexcept {
        auto const tmp = other.descriptor_.load();
        other.descriptor_.store(-1);
        descriptor_.store(tmp);
    }

    descriptor& operator=(const descriptor&) = delete;

    descriptor& operator=(descriptor&& other) noexcept {
        if (this != &other) {
            auto tmp = other.descriptor_.load();
            other.descriptor_.store(-1);
            descriptor_.store(tmp);
        }

        return *this;
    }

    virtual ~descriptor() {
        [[maybe_unused]] auto const result = close();
    }

    [[nodiscard]] bool valid() const noexcept {
        return descriptor_ >= 0;
    }

    [[nodiscard]] int32_t load() const noexcept {
        return descriptor_.load();
    }

    [[nodiscard]] int32_t store(int32_t descriptor) noexcept {
        auto const old_descriptor = load();
        [[maybe_unused]] auto const result = close();
        descriptor_.store(descriptor);
        return old_descriptor;
    }

    [[nodiscard]] std::error_code duplicate(int32_t other) noexcept;

    [[nodiscard]] std::error_code duplicate(const descriptor& other) noexcept {
        if (this != &other) {
            return duplicate(other.descriptor_.load());
        }

        return {};
    }

    [[nodiscard]] int32_t release() noexcept {
        return descriptor_.exchange(-1);
    }

protected:
    [[nodiscard]] virtual std::error_code create() noexcept = 0;

public:
    [[nodiscard]] virtual std::error_code close() noexcept;

    template<std::random_access_iterator It>
    [[nodiscard]] expected_result read(It first, std::size_t count) const noexcept {
        return read(std::as_writable_bytes(std::span(first, count)));
    }

    template<std::random_access_iterator It, class End>
    [[nodiscard]] expected_result read(It first, End last) const noexcept {
        return read(std::as_writable_bytes(std::span(first, last)));
    }

    template<class U, std::size_t N>
    [[nodiscard]] expected_result read(std::array<U, N>& arr) const noexcept {
        return read(std::as_writable_bytes(std::span(arr)));
    }

    [[nodiscard]] expected_result read(std::span<std::byte> buffer) const noexcept {
        return read_impl(static_cast<void*>(buffer.data()),
                         static_cast<std::size_t>(buffer.size()));
    }

    template<std::random_access_iterator It>
    [[nodiscard]] expected_result write(It first, std::size_t count) const noexcept {
        return write(std::as_bytes(std::span(first, count)));
    }

    template<std::random_access_iterator It, class End>
    [[nodiscard]] expected_result write(It first, End last) const noexcept {
        return write(std::as_bytes(std::span(first, last)));
    }

    template<contiguous_container C>
    [[nodiscard]] expected_result write(const C& container) const noexcept {
        return write(std::cbegin(container), std::cend(container));
    }

    template<class U, std::size_t N>
    [[nodiscard]] expected_result write(const std::array<U, N>& arr) const noexcept {
        return write(std::as_bytes(std::span(arr)));
    }

    [[nodiscard]] expected_result write(std::span<const std::byte> buffer) const noexcept {
        return write_impl(static_cast<const void*>(buffer.data()),
                          static_cast<std::size_t>(buffer.size()));
    }

    [[nodiscard]] expected_result splice(const descriptor& source, std::size_t count,
                                         std::optional<int32_t> offset_in = std::nullopt,
                                         std::optional<int32_t> offset_out = std::nullopt,
                                         uint32_t flags = 0ul) const noexcept {
	return splice_impl(source, count, offset_in, offset_out, flags);
    }

    template <typename Period>
    [[nodiscard]] std::error_code select(duration<Period> &&timeout) const noexcept {
        return select(std::chrono::duration_cast<std::chrono::nanoseconds>(timeout).count());
    }

    template <typename Period>
    [[nodiscard]] std::error_code poll(duration<Period> &&timeout, polled_state &state) const noexcept {
        return poll(std::chrono::duration_cast<std::chrono::nanoseconds>(timeout).count(), state);
    }

protected:
    [[nodiscard]] virtual expected_result read_impl(void *buffer, std::size_t buffer_size) const noexcept;
    [[nodiscard]] virtual expected_result write_impl(const void *buffer, std::size_t buffer_size) const noexcept;

    [[nodiscard]] std::error_code select(int64_t timeout_nanoseconds) const noexcept;
    [[nodiscard]] std::error_code poll(int64_t timeout_nanoseconds, polled_state &state) const noexcept;

    [[nodiscard]] virtual expected_result splice_impl(const descriptor& source, std::size_t count,
                                                      std::optional<int32_t> offset_in,
                                                      std::optional<int32_t> offset_out,
                                                      uint32_t flags) const noexcept;
};

// Does not close the descriptor when destroyed
template <class Descriptor> requires std::derived_from<Descriptor, descriptor>
class weak_descriptor {
    Descriptor weak_descriptor_{};
public:
    weak_descriptor() = default;
    explicit weak_descriptor(const Descriptor& desc) {
        [[maybe_unused]] auto const old_descriptor =
            weak_descriptor_.store(desc.load());
    }

    explicit weak_descriptor(int32_t descriptor) {
        [[maybe_unused]] auto const old_descriptor =
            weak_descriptor_.store(descriptor);
    }

    weak_descriptor(const weak_descriptor&) = delete;
    weak_descriptor(weak_descriptor&& other) noexcept {
        [[maybe_unused]] auto const old_descriptor =
            weak_descriptor_.store(other.weak_descriptor_.release());
    }

    weak_descriptor& operator=(const weak_descriptor&) = delete;
    weak_descriptor& operator=(weak_descriptor&& other) noexcept {
        if (this != &other) {
            [[maybe_unused]] auto const old_descriptor =
                weak_descriptor_.store(other.weak_descriptor_.release());
        }

        return *this;
    }

    ~weak_descriptor() {
        [[maybe_unused]] auto const old_descriptor = weak_descriptor_.release();
    }

    Descriptor& load() noexcept {
        return weak_descriptor_;
    }
};

// Utility functions
void report_error(std::ostream& os, const std::error_code &ec, std::string_view prefix = {},
    std::source_location location = std::source_location::current()) noexcept;

[[nodiscard]] std::error_code unlink(std::string_view filename) noexcept;

[[nodiscard]] std::expected<int32_t, std::error_code> fork() noexcept;

[[nodiscard]] std::expected<int32_t, std::error_code> waitpid(int32_t pid, int32_t &status, int32_t options = 0) noexcept;

[[nodiscard]] std::expected<int32_t, std::error_code> waitpid(int32_t &status) noexcept;

} // namespace fd
#endif //FD_DESCRIPTOR_HPP
