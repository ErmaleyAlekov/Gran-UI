#ifndef GRAN_TESTS_INPUT_FILE_HPP
#define GRAN_TESTS_INPUT_FILE_HPP

#include <filesystem>
#include <fstream>
#include <random>

namespace support
{
    class InputFile
    {
    public:
        explicit InputFile(const char* filename)
        {
            auto root = std::filesystem::temp_directory_path();
            const auto prefix = "gran-input-" + std::to_string(std::random_device{}()) + "-";
            for (unsigned attempt = 0; attempt < 64; ++attempt)
            {
                const auto directory = root / (prefix + std::to_string(attempt));
                path = directory / filename;
                std::error_code error;
                if (std::filesystem::create_directory(directory, error)) return;
                if (error && error != std::errc::file_exists)
                    throw std::filesystem::filesystem_error("Cannot create temporary input directory", directory, error);
            }
            throw std::runtime_error("Temporary input directory names exhausted");
        }
        InputFile(const InputFile&) = delete;
        InputFile& operator=(const InputFile&) = delete;
        ~InputFile()
        {
            std::error_code error;
            std::filesystem::remove(path, error);
            std::filesystem::remove(path.parent_path(), error);
        }
        void write(const void* data, std::size_t size) const
        {
            std::ofstream file;
            file.exceptions(std::ios::failbit | std::ios::badbit);
            file.open(path, std::ios::binary);
            file.write(static_cast<const char*>(data), static_cast<std::streamsize>(size));
            file.close();
        }
        std::filesystem::path path;
    };
}

#endif
