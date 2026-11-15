// НАЗНАЧЕНИЕ ФАЙЛА: main.cpp
// Точка запуска приложения. Разбирает параметры командной строки, создаёт Game и выбирает обычный запуск или режим автоматической проверки. Исключения превращаются в понятное сообщение вместо молчаливого падения.
// Как читать: сначала смотрите имя функции, затем её входные данные и условия.
// Слова state/world/runtime — состояние/оборудование/временные ресурсы. Рисунок и логика связаны, но это разные операции.

#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#include "Game.hpp"
#include <iostream>
#ifdef _WIN32
#include <windows.h>
#endif
int main(int argc, char **argv) {
    // Visual Studio и Проводник запускают игру из разных папок.
    // Проверяем папку программы и её родителей: ресурсы могут лежать рядом
    // с EXE либо в корне проекта над x64/Debug или x64/Release.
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
            // Проверяем именно шрифты, а не пустую папку assets от частичного обновления.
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
    // Повторяем обработку элементов или шагов. Границы цикла определяют число итераций; в массиве с N элементами последним допустимым индексом обычно является N−1.
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    try {
        bool requestChapter5 = false, requestChapter4 = false, requestChapter3 = false,
             requestChapter2 = false, requestChapter1 = false;
        // Аргументы позволяют проверять любую главу отдельно от меню.
        for (int i = 1; i < argc; ++i) {
            std::string arg = argv[i];
            auto first = arg.find_first_not_of(" \t\r\n");
            auto last = arg.find_last_not_of(" \t\r\n");
            // Выбираем действие по условию или текущему состоянию. Пропущенная ветвь не выполняет ремонт сама собой: необходимые признаки должны быть подготовлены предыдущими шагами.
            // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
            arg = first == std::string::npos ? "" : arg.substr(first, last - first + 1);
            if (arg == "--chapter5")
                requestChapter5 = true;
            else if (arg == "--chapter4")
                // Выбираем действие по условию или текущему состоянию. Пропущенная ветвь не выполняет ремонт сама собой: необходимые признаки должны быть подготовлены предыдущими шагами.
                // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
                requestChapter4 = true;
            else if (arg == "--chapter3")
                requestChapter3 = true;
            else if (arg == "--chapter2")
                // Выбираем действие по условию или текущему состоянию. Пропущенная ветвь не выполняет ремонт сама собой: необходимые признаки должны быть подготовлены предыдущими шагами.
                // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
                requestChapter2 = true;
            else if (arg == "--chapter1")
                requestChapter1 = true;
            else if (!arg.empty() && arg != "--smoke-handbook" && arg != "--smoke-opening" &&
                     // Проверяем обязательное условие. Если оно нарушено, выполнение этой операции прекращается с диагностикой: продолжать с неверными данными было бы опаснее.
                     arg != "--smoke-final" && arg != "--smoke" && arg != "--smoke-water" &&
                     arg != "--smoke-network" && arg != "--smoke-bio" && arg != "--capture" &&
                     i == 1)
                throw std::runtime_error("Unknown launch argument: " + arg +
                                         // Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
                                         ". Use --chapter1 … --chapter5");
        }
        std::cerr << "OUT OF CODE startup: "
                  << (requestChapter5   ? "chapter 5"
                      // Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
                      : requestChapter4 ? "chapter 4"
                      : requestChapter3 ? "chapter 3"
                      : requestChapter2 ? "chapter 2"
                      : requestChapter1 ? "chapter 1"
                                        // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
                                        : "main menu")
                  << std::endl;
        bool handbookSmoke = argc == 3 && std::string(argv[1]) == "--smoke-handbook";
        bool openingSmoke = argc == 3 && std::string(argv[1]) == "--smoke-opening";
        // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
        bool finalSmoke = argc == 3 && std::string(argv[1]) == "--smoke-final";
        bool waterSmoke = argc == 3 && std::string(argv[1]) == "--smoke-water";
        bool smoke = argc == 3 && std::string(argv[1]) == "--smoke";
        bool networkSmoke = argc == 3 && std::string(argv[1]) == "--smoke-network";
        // Выбираем действие по условию или текущему состоянию. Пропущенная ветвь не выполняет ремонт сама собой: необходимые признаки должны быть подготовлены предыдущими шагами.
        // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
        bool bioSmoke = argc == 3 && std::string(argv[1]) == "--smoke-bio";
        ooc::Game game(handbookSmoke || openingSmoke || finalSmoke || networkSmoke || bioSmoke ||
                       waterSmoke || smoke || (argc == 3 && std::string(argv[1]) == "--capture"));
        if (handbookSmoke)
            // Выбираем действие по условию или текущему состоянию. Пропущенная ветвь не выполняет ремонт сама собой: необходимые признаки должны быть подготовлены предыдущими шагами.
            // Возвращаем результат вызывающему коду или завершаем текущую функцию. Дальнейшие строки этой ветви после return уже не выполняются.
            return game.testHandbook(argv[2]);
        if (openingSmoke)
            return game.testOpening(argv[2]);
        if (finalSmoke)
            // Выбираем действие по условию или текущему состоянию. Пропущенная ветвь не выполняет ремонт сама собой: необходимые признаки должны быть подготовлены предыдущими шагами.
            // Возвращаем результат вызывающему коду или завершаем текущую функцию. Дальнейшие строки этой ветви после return уже не выполняются.
            return game.testFinal(argv[2]);
        if (networkSmoke)
            return game.testNetwork(argv[2]);
        if (requestChapter5)
            // Выбираем действие по условию или текущему состоянию. Пропущенная ветвь не выполняет ремонт сама собой: необходимые признаки должны быть подготовлены предыдущими шагами.
            game.beginChapter5();
        if (requestChapter4 && !requestChapter5)
            game.beginChapter4();
        if (bioSmoke)
            // Выбираем действие по условию или текущему состоянию. Пропущенная ветвь не выполняет ремонт сама собой: необходимые признаки должны быть подготовлены предыдущими шагами.
            // Возвращаем результат вызывающему коду или завершаем текущую функцию. Дальнейшие строки этой ветви после return уже не выполняются.
            return game.testBio(argv[2]);
        if (requestChapter3 && !requestChapter4 && !requestChapter5)
            game.beginChapter3();
        if (waterSmoke)
            // Выбираем действие по условию или текущему состоянию. Пропущенная ветвь не выполняет ремонт сама собой: необходимые признаки должны быть подготовлены предыдущими шагами.
            // Возвращаем результат вызывающему коду или завершаем текущую функцию. Дальнейшие строки этой ветви после return уже не выполняются.
            return game.testWater(argv[2]);
        if (requestChapter2 && !requestChapter3 && !requestChapter4 && !requestChapter5)
            game.beginChapter2();
        if (requestChapter1 && !requestChapter2 && !requestChapter3 && !requestChapter4 &&
            // Возвращаем результат вызывающему коду или завершаем текущую функцию. Дальнейшие строки этой ветви после return уже не выполняются.
            !requestChapter5)
            game.beginChapter1();
        return smoke ? game.smoke(argv[2])
                     : game.run(argc == 3 && std::string(argv[1]) == "--capture" ? argv[2] : "");
    // Выбираем действие по условию или текущему состоянию. Пропущенная ветвь не выполняет ремонт сама собой: необходимые признаки должны быть подготовлены предыдущими шагами.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
#ifdef _WIN32
        if (argc < 2 || std::string(argv[1]).find("--smoke") != 0)
            MessageBoxA(nullptr, e.what(), "OUT OF CODE", MB_OK | MB_ICONERROR);
#endif
        // Возвращаем результат вызывающему коду или завершаем текущую функцию. Дальнейшие строки этой ветви после return уже не выполняются.
        return 1;
    }
}
