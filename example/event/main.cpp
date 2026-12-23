#include <event.hpp>

#include "../utility.hpp"

#include <array>
#include <chrono>
#include <thread>

auto main(int argc, char **argv)->int {

    const std::string event_option{"-e,--event"};

    auto [logger, app] = fd::example::utility::init_app(
        argc, argv, {event_option}, "Test event file descriptor");

    std::string event_option_value{};

    try {
        event_option_value = app->get_option("--event")->as<std::string>();
    }
    catch (const CLI::OptionNotFound &onf) {
        logger->critical(onf.what());
        fmt::print(fg(fmt::color::crimson), "{}\n", onf.what());
        return EXIT_FAILURE;
    }

    fmt::print( fg(fmt::color::green), "\nEXIT!\n");
    return EXIT_SUCCESS;
}
