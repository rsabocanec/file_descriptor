#include "event.hpp"

#include <sys/eventfd.h>

static_assert(EFD_NONBLOCK == fd::event_flags::nonblocking, "EFD_NONBLOCK does not match fd::event_flags::nonblocking");
static_assert(EFD_CLOEXEC == fd::event_flags::close_on_exec, "EFD_CLOEXEC does not match fd::event_flags::close_on_exec");
static_assert(EFD_SEMAPHORE == fd::event_flags::semaphore, "EFD_SEMAPHORE does not match fd::event_flags::semaphore");

std::error_code fd::event::close() noexcept {
    if (descriptor_.load() != -1) {
        if (::close(descriptor_.load()) == -1) {
            return std::make_error_code(static_cast<std::errc>(errno));
        }

        descriptor_ = -1;
    }

    return {};
}

std::error_code fd::event::get(uint64_t &value) const noexcept {
    value = 0;

    if (descriptor_.load() == -1) {
        return std::make_error_code(std::errc::bad_file_descriptor);
    }

    auto const result = ::read(descriptor_.load(), &value, sizeof(value));
    if (result == -1) {
        return std::make_error_code(static_cast<std::errc>(errno));
    }

    if (result != sizeof(value)) {
        return std::make_error_code(std::errc::io_error);
    }

    return {};
}

std::error_code fd::event::put(uint64_t value) const noexcept {
    if (descriptor_.load() == -1) {
        return std::make_error_code(std::errc::bad_file_descriptor);
    }

    auto const result = ::write(descriptor_.load(), &value, sizeof(value));
    if (result == -1) {
        return std::make_error_code(static_cast<std::errc>(errno));
    }

    return {};
}

std::error_code fd::event::create(uint64_t initial_value, int32_t flags) {
    if (descriptor_.load() != -1) {
        return std::make_error_code(std::errc::file_exists);
    }

    auto const result = ::eventfd(initial_value, flags);
    if (result == -1) {
        return std::make_error_code(static_cast<std::errc>(errno));
    }

    descriptor_ = result;
    return {};
}