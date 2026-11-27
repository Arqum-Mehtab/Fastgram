#include "Application.h"
#include <exception>
#include <iostream>
#include <string_view>

int main(int argc, char** argv) {
    try {
        const auto executableDirectory = std::filesystem::absolute(argv[0]).parent_path();
        auto directory = executableDirectory / "data";
        bool smoke = false, demo = true, demoView = false, capture = false;
        for (int i = 1; i < argc; ++i) {
            const std::string_view option(argv[i]);
            if (option == "--smoke-test") smoke = true;
            else if (option == "--capture") { smoke = true; capture = true; }
            else if (option == "--demo-view") demoView = true;
            else if (option == "--empty") demo = false;
            else if (option == "--data" && i + 1 < argc) directory = argv[++i];
            else throw std::invalid_argument("Usage: FASTagram [--data directory] [--empty] [--smoke-test] [--demo-view] [--capture]");
        }
        ftg::Application app(std::move(directory), executableDirectory / "resources", demo);
        return app.run(smoke, demoView, capture);
    } catch (const std::exception& error) {
        std::cerr << "FASTagram: " << error.what() << '\n';
        return 1;
    }
}
