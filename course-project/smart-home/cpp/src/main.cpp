#include "simulator_app.hpp"
#include <iostream>
#include <string_view>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif
    std::cout << std::boolalpha;

    bool demoMode = false;
    for (int i = 1; i < argc; ++i) {
        if (std::string_view(argv[i]) == "--demo") {
            demoMode = true;
            break;
        }
    }

    smarthome::SimulatorApp app(!demoMode);
    if (demoMode) {
        app.RunFullDemo();
    } else {
        app.RunInteractive();
    }
    return 0;
}
