#include <event.hpp>
#include <descriptor.hpp>

#include "../utility.hpp"

#include <array>
#include <chrono>
#include <thread>

auto main(int argc, char **argv)->int {

    const std::string event_option{"-e,--event"};

    auto [logger, app] = fd::example::utility::init_app(
        argc, argv, {{event_option, false}}, "Test event file descriptor");

    uint64_t initial_value{};

    try {
        initial_value = app->get_option("--event")->as<uint64_t>();
    }
    catch (const CLI::OptionNotFound &onf) {
        logger->info(onf.what());
        fmt::print(fg(fmt::color::yellow), "{}\n", onf.what());
    }

    fd::event event(initial_value);

    if (auto const result = fd::fork(); result.has_value()) {
        switch (result.value()) {
            case 0: // Child process
                fmt::println("Child writing {} to event", initial_value + 1);
                if (auto const put_result = event.put(initial_value + 1); put_result) {
                    logger->error("Failed to put event value, error is {}", put_result.message());
                    fmt::print( fg(fmt::color::red), "\nEXIT!\n");
                    return EXIT_FAILURE;
                }

                fmt::print("Child put {} to event!\n", initial_value + 1);
                fmt::print( fg(fmt::color::green), "\nEXIT!\n");
                ::exit(EXIT_SUCCESS);

            default: // Parent process
                std::this_thread::sleep_for(std::chrono::seconds(2));

                fmt::println("Parent about to read!");

                uint64_t value{};
                if (auto const get_result = event.get(value); get_result) {
                    logger->error("Failed to get event value, error is {}", get_result.message());
                    fmt::print( fg(fmt::color::red), "\nEXIT!\n");
                    return EXIT_FAILURE;
                }

                fmt::print("Parent got {} from event!\n", value);
                fmt::print( fg(fmt::color::green), "\nEXIT!\n");
                ::exit(EXIT_SUCCESS);
        }
    }
    else {
        logger->error("Failed to fork, error is {} ({})", result.error().value(), result.error().message());
        return EXIT_FAILURE;
    }
}
