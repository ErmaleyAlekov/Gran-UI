#include "gran/core/i18n.hpp"
#include "gran/markup/compiled_markup.hpp"
#include "gran/utils/file_system.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace
{
    // Лишь полностью записанный файл заменяет предыдущий результат сборки.
    // Replace a previous build artifact only after all new bytes have been written.
    bool publish(const std::string& path, const std::vector<std::uint8_t>& bytes)
    {
        namespace fs = std::filesystem;
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        for (unsigned attempt = 0; attempt < 32; ++attempt)
        {
            const auto dir = path + ".tmp-" + std::to_string(stamp) + "-" + std::to_string(attempt);
            const auto file = gran::fs::joinPath(dir, "artifact");
            std::error_code error;
            if (!fs::create_directory(fs::u8path(dir), error))
            {
                if (error) return false;
                continue;
            }
            struct Cleanup
            {
                const std::string& file;
                const std::string& dir;
                ~Cleanup() { gran::fs::removePath(file); gran::fs::removePath(dir); }
            } cleanup{file, dir};
            std::ofstream stream;
            gran::fs::openFile(stream, file);
            stream.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
            stream.close();
            return stream && gran::fs::renamePath(file, path);
        }
        return false;
    }
}

int main(int argc, char* argv[])
{
    using namespace gran;
    using Message = i18n::Message;
    if (argc != 3 || !markup::isCompiledMarkupPath(argv[2]))
    {
        std::cerr << i18n::format(Message::COMPILE_USAGE) << '\n';
        return 2;
    }
    try
    {
        std::error_code error;
        if (std::filesystem::equivalent(std::filesystem::u8path(argv[1]), std::filesystem::u8path(argv[2]), error))
        {
            std::cerr << i18n::format(Message::COMPILE_SAME_FILE) << '\n';
            return 2;
        }
        if (markup::isCompiledMarkupPath(argv[1]))
        {
            std::cerr << i18n::format(Message::COMPILE_INPUT_XML, {argv[1]}) << '\n';
            return 2;
        }
        const auto bytes = markup::compileMarkupFile(argv[1]);
        if (publish(argv[2], bytes)) return 0;
        std::cerr << i18n::format(Message::COMPILE_WRITE_FAILED, {argv[2]}) << '\n';
    }
    catch (const std::exception& exception)
    {
        std::cerr << argv[1] << ": " << exception.what() << '\n';
    }
    return 1;
}
