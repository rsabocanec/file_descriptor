#include "socket.hpp"

#include <sys/types.h>
#include <sys/socket.h>
#include <sys/sendfile.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

namespace fd {

expected_result socket::splice_impl(const descriptor& source,
		                    std::size_t count,
                                    std::optional<int32_t> offset_in,
				    [[maybe_unused]] std::optional<int32_t> offset_out,
				    [[maybe_unused]] uint32_t flags) const noexcept {

    off_t offset_value = offset_in ? static_cast<off_t>(*offset_in) : 0;

    if (descriptor_.load() != -1) {
        auto const result =
            ::sendfile(descriptor_.load(),
                       source.load(),
                       offset_in ? &offset_value : nullptr,
                       count);

        return result != -1 ? expected_result{static_cast<int32_t>(result)}
                            : std::unexpected(std::make_error_code(static_cast<std::errc>(errno)));
    }

    return std::unexpected(std::make_error_code(std::errc::bad_file_descriptor));
}

std::error_code socket::shutdown() const noexcept {
    if (descriptor_.load() != -1) {
        if (::shutdown(descriptor_.load(), SHUT_RD) == -1) {
            return std::make_error_code(static_cast<std::errc>(errno));
        }
    }

    return {};
}

} // namespace fd
