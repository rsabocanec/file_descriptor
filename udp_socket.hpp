/*
Copyright (c) 2025 robert.sabocanec@gmail.com

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#ifndef FD_UDP_SOCKET_HPP
#define FD_UDP_SOCKET_HPP

#pragma once

#include "datagram_socket.hpp"

#include <string>

namespace fd {

class udp_socket : public datagram_socket {

    bool bound_socket_{false};

public:
    udp_socket() = default;

    [[nodiscard]] std::error_code bind(std::string_view address) noexcept final override {
        auto const result = parse_ip_address(address);
        if (!result) {
            return result.error();
        }

        return bind(std::get<0>(result.value()), std::get<1>(result.value()));
    }

    [[nodiscard]] std::error_code bind(uint16_t port) noexcept {
        return bind({}, port);
    }

    [[nodiscard]] std::error_code bind(std::string_view address, uint16_t port) noexcept;

    [[nodiscard]] expected_result
        read_from(std::span<std::byte> buffer, std::string &address) noexcept final override {
        std::string pure_address{};
        uint16_t port = 0;

        auto const result = read_from(buffer, pure_address, port);

        if (result) {
            address = pure_address;
            address += ":";
            address += std::to_string(port);
        }
        else {
            address.clear();
        }

        return result;
    }

    template<std::random_access_iterator It>
    [[nodiscard]] expected_result read_from(It first, std::size_t count, std::string &address, uint16_t &port) noexcept {
        return read_from(std::as_writable_bytes(std::span(first, count)), address, port);
    }

    template<std::random_access_iterator It, class End>
    [[nodiscard]] expected_result read_from(It first, End last, std::string &address, uint16_t &port) noexcept {
        return read_from(std::as_writable_bytes(std::span(first, last)), address, port);
    }

    template<class U, std::size_t N>
    [[nodiscard]] expected_result read_from(std::array<U, N>& arr, std::string &address, uint16_t &port) noexcept {
        return read_from(std::as_writable_bytes(std::span(arr)), address, port);
    }

    [[nodiscard]] expected_result
        read_from(std::span<std::byte> buffer, std::string &address, uint16_t &port) noexcept;

    [[nodiscard]] expected_result
        write_to(std::span<const std::byte> buffer, std::string_view address) noexcept final override {
        auto const result = parse_ip_address(address);
        if (!result) {
            return std::unexpected(result.error());
        }

        return write_to(buffer, std::get<0>(result.value()), std::get<1>(result.value()));
    }

    template<std::random_access_iterator It>
    [[nodiscard]] expected_result write_to(It first, std::size_t count, std::string_view address, uint16_t port) noexcept {
        return write_to(std::as_bytes(std::span(first, count)), address, port);
    }

    template<std::random_access_iterator It, class End>
    [[nodiscard]] expected_result write_to(It first, End last, std::string_view address, uint16_t port) noexcept {
        return write_to(std::as_bytes(std::span(first, last)), address, port);
    }

    template<contiguous_container C>
    [[nodiscard]] expected_result write_to(const C& container, std::string_view address, uint16_t port) const noexcept {
        return write_to(std::cbegin(container), std::cend(container), address, port);
    }

    template<class U, std::size_t N>
    [[nodiscard]] expected_result write_to(const std::array<U, N>& arr, std::string_view address, uint16_t port) noexcept {
        return write_to(std::as_bytes(std::span(arr)), address, port);
    }

    [[nodiscard]] expected_result
        write_to(std::span<const std::byte> buffer, std::string_view address, uint16_t port) noexcept;

protected:
    [[nodiscard]] std::error_code create() noexcept final override;
};

} // namespace fd

#endif //FD_UDP_SOCKET_HPP
