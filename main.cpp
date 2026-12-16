// Точка запуска программы. Здесь выбирается режим старта, ищется папка assets, создаётся объект Game и обрабатываются критические ошибки.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif 
#include "Game.hpp"
#include <iostream>
#ifdef _WIN32
#include <windows.h>
#endif

// Сначала определяем расположение ресурсов и режим запуска. Затем создаём игру и передаём ей управление.
int main(int argc, char **argv) { 
    const auto launchDirectory = std::filesystem::current_path();
    auto executableDirectory = launchDirectory; 
#ifdef _WIN32
    wchar_t path[32768]; 
    const auto n = GetModuleFileNameW(nullptr, path, 32768);  
    if (n && n < 32768) 
        executableDirectory = std::filesystem::path(path).parent_path();  
#endif
    bool resourcesFound = false;
    for (const auto &start : {executableDirectory, launchDirectory}) { 
        auto candidate = start; 
        for (int level = 0; level < 6; ++level) { 
            if (std::filesystem::is_regular_file(candidate / "assets/fonts/InterfaceSans.ttf") && 
                std::filesystem::is_regular_file(candidate / "assets/fonts/Heading.ttf")) {
                std::filesystem::current_path(candidate); 
                std::cerr << "Resources: " << candidate.string() << std::endl; 
                resourcesFound = true;
                break;
            }
            const auto parent = candidate.parent_path(); 
            if (parent == candidate) 
                break;
            candidate = parent;
        }
        if (resourcesFound) 
            break;
    }
    if (!resourcesFound)
        std::cerr << "Resources missing: unpack the complete assets folder beside OutOfCode.exe "
                     "or in the project root." << std::endl; 

try {
        bool requestChapter5 = false, requestChapter4 = false, requestChapter3 = false,
             requestChapter2 = false, requestChapter1 = false;
        for (int i = 1; i < argc; ++i) { 
            std::string arg = argv[i]; 
            auto first = arg.find_first_not_of(" \t\r\n"); 
            auto last = arg.find_last_not_of(" \t\r\n");
            arg = first == std::string::npos ? "" : arg.substr(first, last - first + 1); 
            if (arg == "--chapter5")
                requestChapter5 = true;
            else if (arg == "--chapter4")
                requestChapter4 = true;
            else if (arg == "--chapter3")
                requestChapter3 = true;
            else if (arg == "--chapter2")
                requestChapter2 = true;
            else if (arg == "--chapter1")
                requestChapter1 = true;
            else if (!arg.empty() && arg != "--smoke-handbook" && arg != "--smoke-opening" &&
                     arg != "--smoke" && arg != "--smoke-network" && arg != "--smoke-bio" && arg != "--capture" &&
                     i == 1)
                throw std::runtime_error("Unknown launch argument: " + arg +

                                         ". Use --chapter1 … --chapter5");
        }

std::cerr << "OUT OF CODE startup: "
                  << (requestChapter5   ? "chapter 5"
                      : requestChapter4 ? "chapter 4"
                      : requestChapter3 ? "chapter 3"
                      : requestChapter2 ? "chapter 2"
                      : requestChapter1 ? "chapter 1"
                                        : "main menu")<< std::endl;
        bool finalSmoke = argc == 3 &&
            std::string(argv[1]) == "--smoke-final";
        bool handbookSmoke = argc == 3 && std::string(argv[1]) == "--smoke-handbook";
        bool openingSmoke = argc == 3 && std::string(argv[1]) == "--smoke-opening";
        bool waterSmoke = argc == 3 && std::string(argv[1]) == "--smoke-water";
        bool smoke = argc == 3 && std::string(argv[1]) == "--smoke";
        bool networkSmoke = argc == 3 && std::string(argv[1]) == "--smoke-network";
        bool bioSmoke = argc == 3 && std::string(argv[1]) == "--smoke-bio";
        ooc::Game game(handbookSmoke || openingSmoke || finalSmoke || networkSmoke || bioSmoke ||
                       waterSmoke || smoke || (argc == 3 && std::string(argv[1]) == "--capture"));
        // Тестовые режимы завершаются после проверки и не переходят в обычный игровой цикл.
        if (handbookSmoke)
            return game.testHandbook(argv[2]);
        if (openingSmoke)
            return game.testOpening(argv[2]);
        if (finalSmoke)
            return game.testFinal(argv[2]);
        if (networkSmoke)
            return game.testNetwork(argv[2]);
        // При прямом запуске выбираем одну главу, даже если передали сразу несколько параметров.
        if (requestChapter5)
            game.beginChapter5();
        if (requestChapter4 && !requestChapter5)
            game.beginChapter4();
        if (bioSmoke)
            return game.testBio(argv[2]);
        if (requestChapter3 && !requestChapter4 && !requestChapter5)
            game.beginChapter3();
        if (waterSmoke)
            return game.testWater(argv[2]);
        if (requestChapter2 && !requestChapter3 && !requestChapter4 && !requestChapter5)
            game.beginChapter2();
        if (requestChapter1 && !requestChapter2 && !requestChapter3 && !requestChapter4 &&
            !requestChapter5)
            game.beginChapter1();
        return smoke ? game.smoke(argv[2]) 
                     : game.run(argc == 3 && std::string(argv[1]) == "--capture" ? argv[2] : ""); 
    } catch (const std::exception &e) { 
        std::cerr << e.what() << '\n'; 
#ifdef _WIN32
        // Учитываем параметры запуска из Visual Studio и командной строки.
        if (argc < 2 || std::string(argv[1]).find("--smoke") != 0) 
            MessageBoxA(nullptr, e.what(), "OUT OF CODE", MB_OK | MB_ICONERROR);
#endif
        return 1; 
    }
}
