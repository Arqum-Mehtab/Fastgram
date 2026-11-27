#include "Application.h"
#include <exception>
#include <iostream>
#include <string_view>

int main(int argc, char** argv) {
    try {
        ftg::Application app;
        return app.run(argc == 2 && std::string_view(argv[1]) == "--smoke-test");
    } catch (const std::exception& error) {
        std::cerr << "FASTagram: " << error.what() << '\n';
        return 1;
    }
}
