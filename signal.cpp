#include "signal.hpp"

#include <algorithm>

#include <sys/signalfd.h>
#include <signal.h>

static_assert(static_cast<int32_t>(fd::signal_type::sighup)    == SIGHUP,    "SIGHUP does not match fd::signal_type::sighup");
static_assert(static_cast<int32_t>(fd::signal_type::sigint)    == SIGINT,    "SIGINT does not match fd::signal_type::sigint");
static_assert(static_cast<int32_t>(fd::signal_type::sigquit)   == SIGQUIT,   "SIGQUIT does not match fd::signal_type::sigquit");
static_assert(static_cast<int32_t>(fd::signal_type::sigill)    == SIGILL,    "SIGILL does not match fd::signal_type::sigill");
static_assert(static_cast<int32_t>(fd::signal_type::sigtrap)   == SIGTRAP,   "SIGTRAP does not match fd::signal_type::sigtrap");
static_assert(static_cast<int32_t>(fd::signal_type::sigabrt)   == SIGABRT,   "SIGABRT does not match fd::signal_type::sigabrt");
static_assert(static_cast<int32_t>(fd::signal_type::sigbus)    == SIGBUS,    "SIGBUS does not match fd::signal_type::sigbus");
static_assert(static_cast<int32_t>(fd::signal_type::sigfpe)    == SIGFPE,    "SIGFPE does not match fd::signal_type::sigfpe");
static_assert(static_cast<int32_t>(fd::signal_type::sigkill)   == SIGKILL,   "SIGKILL does not match fd::signal_type::sigkill");
static_assert(static_cast<int32_t>(fd::signal_type::sigusr1)   == SIGUSR1,   "SIGUSR1 does not match fd::signal_type::sigusr1");
static_assert(static_cast<int32_t>(fd::signal_type::sigsegv)   == SIGSEGV,   "SIGSEGV does not match fd::signal_type::sigsegv");
static_assert(static_cast<int32_t>(fd::signal_type::sigusr2)   == SIGUSR2,   "SIGUSR2 does not match fd::signal_type::sigusr2");
static_assert(static_cast<int32_t>(fd::signal_type::sigpipe)   == SIGPIPE,   "SIGPIPE does not match fd::signal_type::sigpipe");
static_assert(static_cast<int32_t>(fd::signal_type::sigalrm)   == SIGALRM,   "SIGALRM does not match fd::signal_type::sigalrm");
static_assert(static_cast<int32_t>(fd::signal_type::sigterm)   == SIGTERM,   "SIGTERM does not match fd::signal_type::sigterm");
static_assert(static_cast<int32_t>(fd::signal_type::sigstklft) == SIGSTKFLT, "SIGSTKFLT does not match fd::signal_type::sigstklft");
static_assert(static_cast<int32_t>(fd::signal_type::sigchld)   == SIGCHLD,   "SIGCHLD does not match fd::signal_type::sigchld");
static_assert(static_cast<int32_t>(fd::signal_type::sigcont)   == SIGCONT,   "SIGCONT does not match fd::signal_type::sigcont");
static_assert(static_cast<int32_t>(fd::signal_type::sigstop)   == SIGSTOP,   "SIGSTOP does not match fd::signal_type::sigstop");
static_assert(static_cast<int32_t>(fd::signal_type::sigtstp)   == SIGTSTP,   "SIGTSTP does not match fd::signal_type::sigtstp");
static_assert(static_cast<int32_t>(fd::signal_type::sigttin)   == SIGTTIN,   "SIGTTIN does not match fd::signal_type::sigttin");
static_assert(static_cast<int32_t>(fd::signal_type::sigttou)   == SIGTTOU,   "SIGTTOU does not match fd::signal_type::sigttou");
static_assert(static_cast<int32_t>(fd::signal_type::sigurg)    == SIGURG,    "SIGURG does not match fd::signal_type::sigurg");
static_assert(static_cast<int32_t>(fd::signal_type::sigxcpu)   == SIGXCPU,   "SIGXCPU does not match fd::signal_type::sigxcpu");
static_assert(static_cast<int32_t>(fd::signal_type::sigxfsz)   == SIGXFSZ,   "SIGXFSZ does not match fd::signal_type::sigxfsz");
static_assert(static_cast<int32_t>(fd::signal_type::sigvtalrm) == SIGVTALRM, "SIGVTALRM does not match fd::signal_type::sigvtalrm");
static_assert(static_cast<int32_t>(fd::signal_type::sigprof)   == SIGPROF,   "SIGPROF does not match fd::signal_type::sigprof");
static_assert(static_cast<int32_t>(fd::signal_type::sigwinch)  == SIGWINCH,  "SIGWINCH does not match fd::signal_type::sigwinch");
static_assert(static_cast<int32_t>(fd::signal_type::sigpoll)   == SIGPOLL,   "SIGPOLL does not match fd::signal_type::sigpoll");
static_assert(static_cast<int32_t>(fd::signal_type::sigpwr)    == SIGPWR,    "SIGPWR does not match fd::signal_type::sigpwr");
static_assert(static_cast<int32_t>(fd::signal_type::sigsys)    == SIGSYS,    "SIGSYS does not match fd::signal_type::sigsys");

fd::signal::signal(std::vector<signal_type> signals, int32_t create_flags/* = 0*/) noexcept {
    sigset_t sigmask{};
    ::sigemptyset(&sigmask);

    for (auto signal : signals) {
        ::sigaddset(&sigmask, static_cast<int32_t>(signal));
    }

    // Block signals so that they aren't handled according to their default dispositions.
    if (::sigprocmask(SIG_BLOCK, &sigmask, nullptr) != -1) {
        descriptor_ = ::signalfd(-1, &sigmask, create_flags);
        signals_ = std::vector<signal_type>(signals);
    }
}

fd::signal::signal(signal&& other) noexcept
    : descriptor_(other.descriptor_.load()) {
    other.descriptor_ = -1;
}

fd::signal& fd::signal::operator=(signal&& other) noexcept {
    if (this != &other) {
        descriptor_ = other.descriptor_.load();
        other.descriptor_ = -1;
    }

    return *this;
}

std::error_code fd::signal::modify(std::vector<signal_type> signals) noexcept {

    sigset_t current_sigmask{};
    ::sigemptyset(&current_sigmask);
    // Get the current signal mask for the calling thread.
    if (::sigprocmask(SIG_SETMASK, nullptr, &current_sigmask) == -1) {
        return std::make_error_code(static_cast<std::errc>(errno));
    }

    // Unblock the signals so that they can be handled by the process.
    if (::sigprocmask(SIG_UNBLOCK, &current_sigmask, nullptr) == -1) {
        return std::make_error_code(static_cast<std::errc>(errno));
    }

    sigset_t sigmask{};
    ::sigemptyset(&sigmask);

    for (auto signal : signals) {
        if (::sigaddset(&sigmask, static_cast<int32_t>(signal)) == -1) {
            return std::make_error_code(static_cast<std::errc>(errno));
        }
    }

    // Block signals so that they aren't handled according to their default dispositions.
    if (::sigprocmask(SIG_BLOCK, &sigmask, nullptr) == -1) {
        return std::make_error_code(static_cast<std::errc>(errno));
    }

    descriptor_ = ::signalfd(descriptor_.load(), &sigmask, 0);

    signals_ = descriptor_.load() != -1 ? std::vector<signal_type>(signals) : std::vector<signal_type>{};
    return std::error_code{};
}

std::error_code fd::signal::close() noexcept {
    if (descriptor_.load() != -1) {
        if (::close(descriptor_.load()) == -1) {
            return std::make_error_code(static_cast<std::errc>(errno));
        }

        descriptor_ = -1;
    }

    return std::error_code{};
}

std::expected<fd::signal_type, std::error_code> fd::signal::wait() const noexcept {
    if (descriptor_.load() == -1) {
        return std::unexpected(std::make_error_code(std::errc::bad_file_descriptor));
    }

    struct signalfd_siginfo fdsi{};

    auto const result = ::read(descriptor_.load(), &fdsi, sizeof(fdsi));
    if (result == -1) {
        return std::unexpected(std::make_error_code(static_cast<std::errc>(errno)));
    }

    if (result != sizeof(fdsi)) {
        return std::unexpected(std::make_error_code(std::errc::message_size));
    }

    auto const signal_returned = static_cast<signal_type>(fdsi.ssi_signo);

    if (std::find(signals_.begin(), signals_.end(), signal_returned) == signals_.end()) {
         // Signal not in the list of monitored signals
        return std::unexpected(std::make_error_code(std::errc::result_out_of_range));
    }

    return signal_returned;
}
