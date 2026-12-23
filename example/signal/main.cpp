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

    fmt::print( fg(fmt::color::green), "\nEXIT!\n");
    return EXIT_SUCCESS;
}
