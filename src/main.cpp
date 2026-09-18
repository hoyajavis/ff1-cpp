#include "core/game_app.hpp"
#include <iostream>

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    std::cout << "Launching Final Fantasy I (NES C++ Port)..." << std::endl;

    ff1::GameApp app;
    if (!app.init()) {
        std::cerr << "Failed to initialize GameApp." << std::endl;
        return 1;
    }

    app.run();

    std::cout << "Exiting Final Fantasy I C++ Port." << std::endl;
    return 0;
}
