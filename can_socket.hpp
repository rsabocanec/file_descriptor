/*
Copyright (c) 2025 robert.sabocanec@gmail.com

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/
#ifndef FD_CAN_SOCKET_HPP
#define FD_CAN_SOCKET_HPP

#pragma once

#include "bound_socket.hpp"

namespace fd {
struct can_header {
    static constexpr std::size_t msg_num_bits   = 6ull;
    static constexpr std::size_t id_bits        = 8ull;
    static constexpr std::size_t dest_bits      = 7ull;
    static constexpr std::size_t src_bits       = 7ull;
    static constexpr std::size_t type_bits      = 1ull;
    static constexpr std::size_t reserved_bits  = 3ull;

    union {
        struct {
            uint32_t msg_num_   : msg_num_bits;
            uint32_t msg_id_    : id_bits;
            uint32_t dest_      : dest_bits;
            uint32_t src_       : src_bits;
            uint32_t msg_type_  : type_bits;
            uint32_t            : reserved_bits;
        } bitfield_id_;
        uint32_t uint32_id_{};
    };

    can_header() = default;
    explicit can_header(uint32_t id) noexcept : uint32_id_(id) {}

    auto operator<=>(const can_header &other) const noexcept {
        return uint32_id_ <=> other.uint32_id_;
    }
};

enum class can_type : uint8_t {
    standard_frame = 0x00,
    remote_frame = 0x01,
    extended_frame = 0x02,
    //fd_frame = 0x04,
    //fd_bit_rate_switch = 0x08,
    //fd_error_state = 0x10,
    error_frame = 0x40,
    status_frame = 0x80
};

using can_payload = std::array<uint8_t, sizeof(uint64_t)>;

class can_socket_frame {
    can_header header_{};
    can_type frame_type_{can_type::extended_frame};
    can_payload payload_{};
    uint8_t payload_length_{0};

public:
    static std::size_t can_frame_buffer_size;

    can_socket_frame() = default;

    explicit can_socket_frame(uint32_t header, can_type frame_type, can_payload payload, uint8_t payload_length) noexcept
    : header_(header), frame_type_(frame_type), payload_length_(payload_length), payload_(payload) {
    }

    template<std::random_access_iterator It>
    explicit can_socket_frame(It first, std::size_t count) noexcept
    : can_socket_frame(std::as_bytes(std::span(first, count))) {
    }

    template<std::random_access_iterator It, class End>
    explicit can_socket_frame(It first, End last) noexcept
    : can_socket_frame(std::as_bytes(std::span(first, last))) {
    }

    template<class U, std::size_t N>
    explicit can_socket_frame(const std::array<U, N>& arr) noexcept
    : can_socket_frame(std::as_bytes(std::span(arr))) {
    }

    explicit can_socket_frame(std::span<const std::byte> buffer) noexcept;

    can_socket_frame(const can_socket_frame&) = default;
    can_socket_frame(can_socket_frame&&) = default;
    can_socket_frame& operator=(const can_socket_frame&) = default;
    can_socket_frame& operator=(can_socket_frame&&) = default;
    ~can_socket_frame() = default;

    auto operator<=>(const can_socket_frame&) const = default;

    [[nodiscard]] auto header() const noexcept { return header_; }

    void header(uint32_t uint32_id) noexcept { header_.uint32_id_ = uint32_id; }

    void header(uint32_t msg_num, uint32_t msg_id, uint32_t dest, uint32_t src, uint32_t msg_type) noexcept {
        can_header header{};
        header.bitfield_id_ = {
            .msg_num_   = msg_num,
            .msg_id_    = msg_id,
            .dest_     = dest,
            .src_       = src,
            .msg_type_  = msg_type
        };

        header_.uint32_id_ = header.uint32_id_;
    }

    [[nodiscard]] auto frame_type() const noexcept { return frame_type_; }
    void frame_type(can_type frame_type) noexcept { frame_type_ = frame_type; }

    [[nodiscard]] auto payload() const noexcept { return payload_; }
    void payload(const can_payload& payload) noexcept { payload_ = payload; }

    [[nodiscard]] auto payload_length() const noexcept { return payload_length_; }
    void payload_length(uint8_t payload_length) noexcept { payload_length_ = payload_length; }

    [[nodiscard]] auto msg_num() const noexcept { return header_.bitfield_id_.msg_num_; }
    [[nodiscard]] auto msg_id() const noexcept { return header_.bitfield_id_.msg_id_; }
    [[nodiscard]] auto dest() const noexcept { return header_.bitfield_id_.dest_; }
    [[nodiscard]] auto src() const noexcept { return header_.bitfield_id_.src_; }
    [[nodiscard]] auto msg_type() const noexcept { return header_.bitfield_id_.msg_type_; }


    template<std::random_access_iterator It>
    [[nodiscard]] expected_result as_bytes(It first, std::size_t count) const noexcept {
        return as_bytes(std::as_writable_bytes(std::span(first, count)));
    }

    template<std::random_access_iterator It, class End>
    [[nodiscard]] expected_result as_bytes(It first, End last) const noexcept {
        return as_bytes(std::as_writable_bytes(std::span(first, last)));
    }

    template<class U, std::size_t N>
    [[nodiscard]] expected_result as_bytes(std::array<U, N>& arr) const noexcept {
        return as_bytes(std::as_writable_bytes(std::span(arr)));
    }

    [[nodiscard]] expected_result as_bytes(std::span<std::byte> buffer) const noexcept;
};

class can_socket : public bound_socket {
public:
    can_socket() = default;

    [[nodiscard]] std::error_code bind(std::string_view address) noexcept final override;

protected:
    [[nodiscard]] std::error_code create() noexcept final override;
};

} // namespace fd

#endif //FD_CAN_SOCKET_HPP
