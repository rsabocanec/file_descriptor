/*
Copyright (c) 2026 robert.sabocanec@gmail.com

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#ifndef FD_SHARED_MEMORY_HPP
#define FD_SHARED_MEMORY_H

#pragma once

#include "file.hpp"

namespace fd {
class shared_memory : public file {
    std::string path_; // Need to store the path for unlinking the shared memory object
public:
    shared_memory() = default;
    shared_memory(const shared_memory&) = delete;
    shared_memory(shared_memory&&) = delete;
    shared_memory& operator=(const shared_memory&) = delete;
    shared_memory& operator=(shared_memory&&) = delete;
    virtual ~shared_memory() = default;

    [[nodiscard]] std::error_code open( std::string_view path,
                                        int32_t flags = open_flags::read_write | open_flags::create,
                                        int32_t mode = open_mode::read_by_owner
                                                     | open_mode::write_by_owner
                                                     | open_mode::read_by_group
                                                     | open_mode::read_by_others) noexcept final override;
    [[nodiscard]] std::error_code close() noexcept final override;
};
}
#endif //FD_SHARED_MEMORY_HPP