/*
** gran_gallery — интерактивная витрина: разметка samples/showcase.xml в окне с действиями.
** Вызов: gran_gallery [разметка.xml] [--debug] [--exit-after секунды]
**
** gran_gallery — an interactive showcase: the samples/showcase.xml markup in a window with actions.
** Usage: gran_gallery [markup.xml] [--debug] [--exit-after seconds]
*/
#include "gran/res/resources.hpp"
#include "gallery_actions.hpp"
#include "gran/core/gran_exception.hpp"

#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

#include "gran/utils/file_system.hpp"
#include "gran/utils/program_arguments.hpp"

namespace
{
    /*
    ** Витрина по умолчанию: сначала от текущей папки (запуск из корня проекта), затем от папки
    ** программы (двойной щелчок по bin/gran_gallery.exe — текущая папка тогда bin/).
    **
    ** The default showcase: first from the current folder (a run from the project root), then from the program
    ** folder (a double click on bin/gran_gallery.exe — the current folder is bin/ then).
    */
    std::string defaultMarkup(const char* program)
    {
        std::string local = "samples/showcase.xml";
        std::string besideProgram = gran::fs::normalizePath(
            gran::fs::joinPath(gran::fs::joinPath(gran::fs::parentPath(program), ".."), local));

        if (!gran::fs::pathExists(local) && gran::fs::pathExists(besideProgram))
            return besideProgram;
        return local;
    }

    /*
    ** Аргумент, который не стал ключом: разметка, если не похож на ключ. Похожий на ключ (начинается с дефиса
    ** или с длинного тире, которое подставляют текстовые редакторы и просмотрщики Markdown вместо «--»)
    ** не считается файлом, иначе программа молча откроет файл «--vulkan» и упадёт с непонятной ошибкой.
    **
    ** An argument that did not become a key: the markup, unless it looks like a key. One that looks like a key
    ** (starts with a hyphen or with the en/em dash that text editors and Markdown viewers put instead of "--")
    ** is not taken as a file, otherwise the program silently opens a "--vulkan" file and fails with an obscure error.
    */
    void acceptMarkup(const char* argument, std::string& markup)
    {
        // Длинное тире U+2013 и U+2014 в UTF-8 / The en dash U+2013 and the em dash U+2014 in UTF-8
        const bool dash = std::strncmp(argument, "\xE2\x80\x93", 3) == 0 || std::strncmp(argument, "\xE2\x80\x94", 3) == 0;

        if (argument[0] != '-' && !dash)
        {
            markup = argument;
            return;
        }
        std::cerr << "gran_gallery: неизвестный ключ \"" << argument << "\" (ключи пишутся двумя дефисами: --vulkan)\n"
                  << "gran_gallery: unknown key \"" << argument << "\" (keys are written with two hyphens: --vulkan)\n";
    }

    // Нулевой интервал отключает таймер. / A zero interval disables the timer.
    double exitDelay(const char* value)
    {
        char* end = nullptr;
        errno = 0;
        const double seconds = std::strtod(value, &end);
        if (end == value || *end != '\0' || errno == ERANGE || !std::isfinite(seconds) || seconds < 0)
            throw gran::GranException(gran::ErrorCode::INVALID_ARGUMENT, "--exit-after <seconds >= 0>");
        return seconds;
    }

    // Ключи командной строки / The command line keys
    gran::AppOptions parseOptions(int argc, char* argv[], std::string& markup)
    {
        gran::AppOptions options;

        // Журнал и отчёт о сбое галереи: %LOCALAPPDATA%\GranGallery (Windows), ~/.local/state/GranGallery (Linux)
        // The gallery log and crash report: %LOCALAPPDATA%\GranGallery (Windows), ~/.local/state/GranGallery (Linux)
        options.appName = "GranGallery";

        for (int index = 1; index < argc; ++index)
        {
            if (std::strcmp(argv[index], "--debug") == 0)
                options.debugLayer = true;
            else if (std::strcmp(argv[index], "--watch") == 0)
                options.watchMarkup = true;
            else if (std::strcmp(argv[index], "--d3d11") == 0)
                options.backend = gran::rhi::BackendKind::D3D11;
            else if (std::strcmp(argv[index], "--d3d12") == 0)
                options.backend = gran::rhi::BackendKind::D3D12;
            else if (std::strcmp(argv[index], "--vulkan") == 0)
                options.backend = gran::rhi::BackendKind::VULKAN;
            else if (std::strcmp(argv[index], "--software") == 0)
                options.forceWarp = true;
            else if (std::strcmp(argv[index], "--warp") == 0)
                options.forceWarp = true;
            else if (std::strcmp(argv[index], "--exit-after") == 0)
                options.exitAfter = exitDelay(index + 1 < argc ? argv[++index] : "");
            else
                acceptMarkup(argv[index], markup);
        }
        return options;
    }
}

// Точка входа: разметка, действия, цикл окна / The entry point: the markup, the actions, the window loop
// Аргументы — в UTF-8 (gran::programArguments): на Windows argv в ANSI теряет «日本» в путях (Т-56)
// The arguments are in UTF-8 (gran::programArguments): on Windows the ANSI argv loses "日本" in paths (T-56)
int main(int argc, char* argv[])
{
    std::vector<std::string> arguments = gran::programArguments(argc, argv);
    std::vector<char*> utf8;

    for (std::string& argument : arguments)
        utf8.push_back(&argument[0]);
    argc = static_cast<int>(utf8.size());
    argv = utf8.data();
    std::string markup = arguments.empty() ? "samples/showcase.xml" : defaultMarkup(argv[0]);

    try
    {
        gran::Application application(parseOptions(argc, argv, markup));
        // Встроенные примеры (examples/gallery/resources.xml): gran_gallery res:/samples/program.xml
        // The embedded samples (examples/gallery/resources.xml): gran_gallery res:/samples/program.xml
        gran::res::mount(granResources_gallery());
        if (gallery::openRichDocument(application, markup))
            return application.run();
        application.loadFile(markup);
        gallery::registerActions(application);
        gallery::registerTimers(application);
        gallery::registerPlatform(application, markup);
        gallery::registerEvents(application);
        gallery::registerProgram(application, markup);
        gallery::registerTabs(application);
        return application.run();
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
