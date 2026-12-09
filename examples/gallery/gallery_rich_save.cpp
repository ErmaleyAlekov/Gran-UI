#include "gallery_actions.hpp"
#include "gran/markup/rich_text.hpp"
#include "gran/utils/file_system.hpp"
#include <filesystem>
#include <fstream>
#include <random>

namespace gallery
{
    // Временный файл находится на том же томе. У каждого сохранения своя папка.
    // The temporary file is on the destination volume. Each save owns its staging directory.
    static bool writeDocument(const std::string& path, const std::string& text)
    {
        namespace fs = std::filesystem;
        auto parent = fs::u8path(path).parent_path();
        auto staging = parent / (".gran-save-" + std::to_string(std::random_device{}()));
        std::error_code error;
        if (!fs::create_directory(staging, error)) return false;
        auto temp = staging / "document";
        struct Cleanup
        {
            const fs::path& temp;
            const fs::path& directory;
            ~Cleanup() { std::error_code ec; fs::remove(temp, ec); fs::remove(directory, ec); }
        } cleanup{temp, staging};
        std::ofstream stream(temp, std::ios::binary);
        stream.write(text.data(), static_cast<std::streamsize>(text.size()));
        stream.close();
        return stream && gran::fs::renamePath(temp.u8string(), path);
    }

    void saveRichDocument(gran::Application& application, gran::ui::Node& owner, bool markdown)
    {
        gran::FileDialogOptions options;
        options.defaultExtension = markdown ? "md" : "html";
        options.fileName = "document." + options.defaultExtension;
        options.filters = {{markdown ? "Markdown" : "HTML", markdown ? "*.md" : "*.html"}};
        auto path = application.saveFileDialog(options, &owner);
        auto* document = application.find("richDocument");
        if (path.empty() || !document) return;
        const auto destination = std::filesystem::absolute(std::filesystem::u8path(path)).parent_path().u8string();
        auto text = markdown ? gran::markup::richTextMarkdown(*document, destination) : gran::markup::richTextHtml(*document, destination);
        bool saved = writeDocument(path, text);
        auto* status = application.find("richStatus");
        if (!status) return;
        status->content.text = (saved ? "Сохранено: " : "Ошибка записи: ") + path;
        gran::ui::markDirty(*status, gran::ui::DIRTY_LAYOUT | gran::ui::DIRTY_PAINT);
    }
}
