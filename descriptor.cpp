#ifndef _GNU_SOURCE
# define _GNU_SOURCE
#endif

#include "descriptor.hpp"

#include <ostream>

#ifdef _STACKTRACE_SUPPORTED
# include <stacktrace>
#endif

#include <cstring>

#include <sys/types.h>
#include <sys/select.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <poll.h>
#include <signal.h>

#define _FILE_OFFSET_BITS 64
#include <unistd.h>

namespace fd {

void polled_state::set_state(int16_t revents) noexcept {
    has_something_to_read_ = revents & POLLIN;
    has_something_to_write_ = revents & POLLOUT;
    has_error_ = revents & POLLERR;
    has_hangup_ = revents & POLLHUP;
    has_peer_closed_ = revents & POLLRDHUP;
    has_invalid_request_ = revents & POLLNVAL;
    has_exception_ = revents & POLLPRI;
}

std::error_code descriptor::close() noexcept {
    if (descriptor_.load() != -1) {
        if (::close(descriptor_.load()) == -1) {
            return std::make_error_code(static_cast<std::errc>(errno));
        }

        descriptor_ = -1;
    }

    return {};
}

std::error_code descriptor::duplicate(int32_t other) noexcept {
    if (descriptor_.load() == -1) {
        descriptor_ = ::dup(other);
        return descriptor_ == -1 ? std::make_error_code(static_cast<std::errc>(errno)) : std::error_code{};
    }
    else {
        int32_t new_descriptor = ::dup2(other, descriptor_.load());
        if (new_descriptor == -1) {
            return std::make_error_code(static_cast<std::errc>(errno));
        }

        if (::close(descriptor_.load()) == -1) {
            int32_t close_errno = errno;
            ::close(new_descriptor); // Attempt to close the new descriptor
            return std::make_error_code(static_cast<std::errc>(close_errno));
        }

        descriptor_ = new_descriptor;
        return {};
    }
}


expected_result descriptor::read_impl(void *buffer, std::size_t buffer_size) const noexcept {
    if (descriptor_.load() != -1) {
        auto const result = ::read(descriptor_.load(), buffer, buffer_size);

        return result != -1 ? expected_result{result}
                            : std::unexpected(std::make_error_code(static_cast<std::errc>(errno)));
    }

    return std::unexpected(std::make_error_code(std::errc::bad_file_descriptor));
}

expected_result descriptor::write_impl(const void *buffer, std::size_t buffer_size) const noexcept {
    if (descriptor_.load() != -1) {
        auto const result = ::write(descriptor_.load(), buffer, buffer_size);

        return result != -1 ? expected_result{result}
                            : std::unexpected(std::make_error_code(static_cast<std::errc>(errno)));
    }

    return std::unexpected(std::make_error_code(std::errc::bad_file_descriptor));
}

expected_result descriptor::splice_impl(const descriptor& source, std::size_t count,
                                        std::optional<int32_t> offset_in/* = std::nullopt*/,
                                        std::optional<int32_t> offset_out/* = std::nullopt*/,
                                        uint32_t flags/* = 0ul*/) const noexcept {

    off_t offset_in_value = offset_in ? static_cast<off_t>(*offset_in) : 0;
    off_t offset_out_value = offset_out ? static_cast<off_t>(*offset_out) : 0;

    if (descriptor_.load() != -1) {
        auto const result =
            ::copy_file_range(source.descriptor_.load(),
                              offset_in ? &offset_in_value : nullptr,
                              descriptor_.load(),
                              offset_out ? &offset_out_value : nullptr,
                              count, flags);

        return result != -1 ? expected_result{result}
                            : std::unexpected(std::make_error_code(static_cast<std::errc>(errno)));
    }

    return std::unexpected(std::make_error_code(std::errc::bad_file_descriptor));
}

std::error_code descriptor::select(int64_t timeout_nanoseconds) const noexcept {
    if (descriptor_.load() == -1) {
        return std::make_error_code(std::errc::bad_file_descriptor);
    }

    sigset_t sigmask{};

    ::sigemptyset(&sigmask);
    ::sigaddset(&sigmask, SIGINT);
    ::sigaddset(&sigmask, SIGTERM);
    ::sigaddset(&sigmask, SIGHUP);
    ::sigaddset(&sigmask, SIGQUIT);
    ::sigaddset(&sigmask, SIGABRT);

    sigset_t oldmask{};

    const struct timespec ts {
        .tv_sec = static_cast<time_t>(timeout_nanoseconds / 1'000'000'000),
        .tv_nsec = static_cast<long>(timeout_nanoseconds % 1'000'000'000)
    };

    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(descriptor_.load(), &rfds);

    ::pthread_sigmask(SIG_SETMASK, nullptr, &oldmask);

    int32_t ready{};
    int32_t error{};

    pthread_cleanup_push([](void *arg) {
        ::pthread_sigmask(SIG_SETMASK, static_cast<sigset_t*>(arg), nullptr);
    }, &oldmask);

    ready = ::pselect(descriptor_.load() + 1, &rfds, nullptr, nullptr, &ts, &sigmask);

    if (ready == -1) {
        error = errno;
    }

    pthread_cleanup_pop(0);

    if (error != 0) {
        return std::make_error_code(static_cast<std::errc>(error));
    }

    return ready > 0 ? std::error_code{}
                     : std::make_error_code(std::errc::timed_out);
}

std::error_code descriptor::poll(int64_t timeout_nanoseconds, polled_state &state) const noexcept {
    state = {};

    if (descriptor_.load() == -1) {
        return std::make_error_code(std::errc::bad_file_descriptor);
    }

    sigset_t sigmask{};

    ::sigemptyset(&sigmask);
    ::sigaddset(&sigmask, SIGINT);
    ::sigaddset(&sigmask, SIGTERM);
    ::sigaddset(&sigmask, SIGHUP);
    ::sigaddset(&sigmask, SIGQUIT);
    ::sigaddset(&sigmask, SIGABRT);

    sigset_t oldmask{};

    const struct timespec ts {
        .tv_sec = static_cast<time_t>(timeout_nanoseconds / 1'000'000'000),
        .tv_nsec = static_cast<long>(timeout_nanoseconds % 1'000'000'000)
    };

    struct pollfd pfd{
        .fd = descriptor_.load(),
        .events = POLLIN | POLLERR | POLLHUP | POLLNVAL | POLLRDHUP | POLLPRI,
        .revents = 0
    };

    ::pthread_sigmask(SIG_SETMASK, nullptr, &oldmask);

    int32_t ready{};
    int32_t error{};

    pthread_cleanup_push([](void *arg) {
        ::pthread_sigmask(SIG_SETMASK, static_cast<sigset_t*>(arg), nullptr);
    }, &oldmask);

    ready = ::ppoll(&pfd, 1, &ts, &sigmask);

    if (ready == -1) {
        error = errno;
    }

    pthread_cleanup_pop(0);

    state.set_state(pfd.revents);

    if (error != 0) {
        return std::make_error_code(static_cast<std::errc>(error));
    }

    return ready > 0 ? std::error_code{}
                     : std::make_error_code(std::errc::timed_out);
}

// Utility functions
void report_error(std::ostream& os, const std::error_code &ec, std::string_view prefix,
                  std::source_location location) noexcept {
    os  << prefix << "Error " << ec.value() << " (" << ec.category().name() << "): "
        << '[' << ec.message() << "]\t"
        << "in " << location.file_name()
        << " (" << location.function_name() << "), line "
        << location.line() << '\n'
        << "\nStack trace:\n"
#ifdef _STACKTRACE_SUPPORTED
        << std::stacktrace::current() << '\n'
#endif
        ;
}

std::error_code unlink(std::string_view filename) noexcept {
    const int32_t result = ::unlink(filename.data());
    return result == -1 ? std::make_error_code(static_cast<std::errc>(errno)) : std::error_code{};
}

std::expected<int32_t, std::error_code> fork() noexcept {
    auto const pid = ::fork();
    if (pid == -1) {
        return std::unexpected(std::make_error_code(static_cast<std::errc>(errno)));
    }

    return pid;
}

std::expected<int32_t, std::error_code> waitpid(int32_t pid, int32_t &status, int32_t options/* = 0*/) noexcept {
    if (auto const result = ::waitpid(pid, &status, options); result == -1) {
        return std::unexpected(std::make_error_code(static_cast<std::errc>(errno)));
    }
    else {
        return result;
    }
}

std::expected<int32_t, std::error_code> waitpid(int32_t &status) noexcept {
    return waitpid(-1, status, 0);
}
} // namespace fd
