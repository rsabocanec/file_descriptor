#include <signal.hpp>

#include "../utility.hpp"

#include <array>
#include <chrono>
#include <thread>

auto main(int argc, char **argv)->int {

    const std::string signal_option{"-s,--signal"};

    auto [logger, app] = fd::example::utility::init_app(
        argc, argv, {signal_option}, "Test signal file descriptor");

    std::string signal_option_value{};

    try {
        signal_option_value = app->get_option("--signal")->as<std::string>();
    }
    catch (const CLI::OptionNotFound &onf) {
        logger->critical(onf.what());
        fmt::print(fg(fmt::color::crimson), "{}\n", onf.what());
        return EXIT_FAILURE;
    }

    std::vector<fd::signal_type> signals = {};

    std::size_t pos{0};
    std::size_t old_pos{0};

    while (pos != std::string::npos) {
        pos = signal_option_value.find_first_of(',', old_pos);
        std::string_view current_signal = signal_option_value.substr(old_pos, pos != std::string::npos ? pos - old_pos : pos);
        try {
            signals.push_back(fd::from_string(current_signal));
        }
        catch (const std::system_error &se) {
            logger->critical(se.what());
            fmt::print(fg(fmt::color::crimson), "Unknown signal type: {}\n{}\n", current_signal, se.what());
            return EXIT_FAILURE;
        }

        if (pos != std::string::npos) {
            old_pos = ++pos;
        }
    }

    fd::signal signal(signals);

    auto const wait_signal = signal.wait();

    if (!wait_signal) {
        logger->error("Wait signal failed; {} '{}'", wait_signal.error().value(), wait_signal.error().message());
    }
    else {
        fmt::print(fg(fmt::color::green), "Caught signal '{}'\n", fd::signal_name(wait_signal.value()));
        logger->info("Caught signal '{}'", fd::signal_name(wait_signal.value()));
    }

    fmt::print( fg(fmt::color::green), "\nEXIT!\n");
    return EXIT_SUCCESS;
}
