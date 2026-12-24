/*
Copyright (c) 2026 robert.sabocanec@gmail.com

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#ifndef FD_FILE_HPP
#define FD_FILE_HPP

#pragma once

#include "descriptor.hpp"

namespace fd {

struct open_flags {
    static constexpr int32_t read_only = 00;
    static constexpr int32_t write_only = 01;
    static constexpr int32_t read_write = 02;
    static constexpr int32_t create = 0100;
    static constexpr int32_t exclusive = 0200;
    static constexpr int32_t truncate = 01000;
    static constexpr int32_t append = 02000;
    static constexpr int32_t nonblocking = 04000;
    static constexpr int32_t close_on_exec = 02000000;
    static constexpr int32_t semaphore = 04000000;
};


struct open_mode {
    static constexpr int32_t read_by_owner = 0400;
    static constexpr int32_t write_by_owner = 0200;
    static constexpr int32_t exec_by_owner = 0100;
    static constexpr int32_t all_by_owner = read_by_owner | write_by_owner | exec_by_owner;

    static constexpr int32_t read_by_group = read_by_owner >> 3;
    static constexpr int32_t write_by_group = write_by_owner >> 3;
    static constexpr int32_t exec_by_group = exec_by_owner >> 3;
    static constexpr int32_t all_by_group = read_by_group | write_by_group | exec_by_group;

    static constexpr int32_t read_by_others = read_by_group >> 3;
    static constexpr int32_t write_by_others = write_by_group >> 3;
    static constexpr int32_t exec_by_others= exec_by_group >> 3;
    static constexpr int32_t all_by_others = read_by_others | write_by_others | exec_by_others;
};

enum class seek_position : int32_t {
    set = 0,    // SEEK_SET
    current = 1,// SEEK_CUR
    end = 2,    // SEEK_END
    data = 3,   // SEEK_DATA
    hole = 4    // SEEK_HOLE
};

enum class memory_map_access : int32_t {
    read = 1,       // PROT_READ,
    write = 2,      // PROT_WRITE,
    readwrite = 3   // PROT_READ | PROT_WRITE
};


enum class memory_map_sync_flags : int32_t {
    async = 1,      // MS_ASYNC,
    invalidate = 2, // MS_INVALIDATE,
    sync = 4        // MS_SYNC
};


class basic_file : public descriptor {
public:
    basic_file() = default;
    basic_file(const basic_file&) = delete;
    basic_file(basic_file&&) = default;

    basic_file& operator=(const basic_file&) = delete;
    basic_file& operator=(basic_file&&) = default;

    virtual ~basic_file() {
        [[maybe_unused]] auto const result = close();
    }

    [[nodiscard]] virtual std::error_code open( std::string_view path,
                                                int32_t flags = open_flags::read_write
                                                              | open_flags::create,
                                                int32_t mode  = open_mode::read_by_owner
                                                              | open_mode::write_by_owner
                                                              | open_mode::read_by_group
                                                              | open_mode::read_by_others) noexcept;

    [[nodiscard]] int64_t size() const noexcept;

    [[nodiscard]] std::error_code truncate(std::size_t size) const noexcept;

    [[nodiscard]] std::error_code deallocate(std::size_t size) const noexcept {
        return truncate(size);
    }

    [[nodiscard]] std::error_code seek(seek_position position, int64_t offset, int64_t &new_offset) const noexcept;

    [[nodiscard]] std::error_code seek(seek_position position, int64_t offset) const noexcept {
        int64_t new_offset = 0;
        return seek(position, offset, new_offset);
    }

    [[nodiscard]] std::error_code seek(seek_position position) const noexcept {
        return seek(position, 0);
    }

    [[nodiscard]] std::error_code seek(int64_t offset) const noexcept {
        return seek(seek_position::current, offset);
    }

    [[nodiscard]] std::error_code reset_position() const noexcept {
        return seek(seek_position::set, 0);
    }

protected:
    [[nodiscard]] std::error_code create() noexcept final override {
        return {};
    }
};


class file : public basic_file {
    void* memory_map_addr_{nullptr};
    std::size_t memory_map_length_{0};
    std::size_t memory_lock_length_{0};

public:
    file() = default;
    file(const file&) = delete;
    file(file&&) = default;

    file& operator=(const file&) = delete;
    file& operator=(file&&) = default;

    virtual ~file() {
        [[maybe_unused]] auto result = memory_unlock();
        result = memory_sync(memory_map_sync_flags::sync);
        result = memory_unmap();
        result = close();
    }

    [[nodiscard]] std::error_code memory_map(memory_map_access access, std::size_t size = 0) noexcept;
    [[nodiscard]] std::error_code memory_unmap() noexcept;
    [[nodiscard]] std::error_code memory_sync(memory_map_sync_flags flags) noexcept;
    [[nodiscard]] std::error_code memory_lock(std::size_t size = 0) noexcept;
    [[nodiscard]] std::error_code memory_unlock() noexcept;

    [[nodiscard]] void* memory_map_address() const noexcept {
        return memory_map_addr_;
    }

    [[nodiscard]] std::size_t memory_map_size() const noexcept {
        return memory_map_length_;
    }

    [[nodiscard]] std::size_t memory_lock_size() const noexcept {
        return memory_lock_length_;
    }
};


struct memory_file_flags {
    static constexpr int32_t close_on_exec = 01;
    static constexpr int32_t allow_sealing = 02;
    static constexpr int32_t huge_table = 04;

    static constexpr int32_t huge_64KB = (16U << 26);
    static constexpr int32_t huge_512KB = (19U << 26);
    static constexpr int32_t huge_1MB = (20U << 26);
    static constexpr int32_t huge_2MB = (21U << 26);
    static constexpr int32_t huge_8MB = (23U << 26);
    static constexpr int32_t huge_16MB = (24U << 26);
    static constexpr int32_t huge_32MB = (25U << 26);
    static constexpr int32_t huge_256MB = (28U << 26);
    static constexpr int32_t huge_512MB = (29U << 26);
    static constexpr int32_t huge_1GB = (30U << 26);
    static constexpr int32_t huge_2GB = (31U << 26);
    static constexpr int32_t huge_16GB = (34U << 26);
};


class memory_file : public file {
public:
    memory_file() = default;
    memory_file(const memory_file&) = delete;
    memory_file(memory_file&&) = default;

    memory_file& operator=(const memory_file&) = delete;
    memory_file& operator=(memory_file&&) = default;

    virtual ~memory_file() {
        [[maybe_unused]] auto const result = close();
    }

    [[nodiscard]] std::error_code open( std::string_view path,
                                        int32_t flags = memory_file_flags::allow_sealing,
                                        [[maybe_unused]] int32_t mode = 0) noexcept final override;
};


class reader {
    basic_file file_;
public:
    reader() = delete;
    explicit reader(std::string_view path) {
        [[maybe_unused]] auto const result = file_.open(path, open_flags::read_only);
    }

    reader(const reader&) = delete;
    reader(reader&&) = default;

    reader& operator=(const reader&) = delete;
    reader& operator=(reader&&) = default;

    ~reader() = default;

    bool valid() const noexcept {
        return file_.valid();
    }

    template<std::random_access_iterator It>
    [[nodiscard]] expected_result read(It first, std::size_t count) const noexcept {
        return file_.read(first, count);
    }

    template<std::random_access_iterator It, class End>
    [[nodiscard]] expected_result read(It first, End last) const noexcept {
        return file_.read(first, last);
    }

    template<class U, std::size_t N>
    [[nodiscard]] expected_result read(std::array<U, N>& arr) const noexcept {
        return file_.read(arr);
    }

    [[nodiscard]] expected_result read(std::span<std::byte> buffer) const noexcept {
        return file_.read(buffer);
    }

    template <typename Period>
    [[nodiscard]] auto select(duration<Period> &&timeout) const noexcept {
        return file_.select(std::forward<duration<Period>>(timeout));
    }

    template <typename Period>
    [[nodiscard]] auto poll(duration<Period> &&timeout, polled_state &state) const noexcept {
        return file_.poll(std::forward<duration<Period>>(timeout), state);
    }
};


class writer {
    basic_file file_;
public:
    writer() = delete;
    explicit writer(std::string_view path) {
        [[maybe_unused]] auto const result = file_.open(path, open_flags::write_only | open_flags::create);
    }

    writer(const writer&) = delete;
    writer(writer&&) = default;

    writer& operator=(const writer&) = delete;
    writer& operator=(writer&&) = default;

    ~writer() = default;

    bool valid() const noexcept {
        return file_.valid();
    }

    template<std::random_access_iterator It>
    [[nodiscard]] expected_result write(It first, std::size_t count) const noexcept {
        return file_.write(first, count);
    }

    template<std::random_access_iterator It, class End>
    [[nodiscard]] expected_result write(It first, End last) const noexcept {
        return file_.write(first, last);
    }

    template<class U, std::size_t N>
    [[nodiscard]] expected_result write(const std::array<U, N>& arr) const noexcept {
        return file_.write(arr);
    }

    [[nodiscard]] expected_result write(std::span<const std::byte> buffer) const noexcept {
        return file_.write(buffer);
    }

    template <typename Period>
    [[nodiscard]] auto select(duration<Period> &&timeout) const noexcept {
        return file_.select(std::forward<duration<Period>>(timeout));
    }

    template <typename Period>
    [[nodiscard]] auto poll(duration<Period> &&timeout, polled_state &state) const noexcept {
        return file_.poll(std::forward<duration<Period>>(timeout), state);
    }
};


// Utility functions
[[nodiscard]] std::error_code make_fifo(std::string_view filename, int32_t mode = open_mode::read_by_owner
                                                                                | open_mode::write_by_owner
                                                                                | open_mode::read_by_group
                                                                                | open_mode::read_by_others) noexcept;
}

#endif //FD_FILE_HPP