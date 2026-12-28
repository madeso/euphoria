#include "eu/editor/filelist.h"

#include <algorithm>
#include <filesystem>

namespace
{
    namespace internal
    {
        std::vector<std::filesystem::directory_entry> list_files(const std::string& dir)
        {
            try
            {
                std::vector<std::filesystem::directory_entry> ret;
                auto listed_files = std::filesystem::recursive_directory_iterator{ std::filesystem::current_path() / dir };
                for (const auto& relative_file : listed_files)
                {
                    ret.emplace_back(relative_file);
                }
                return ret;
            }
            catch (std::filesystem::filesystem_error const& ex)
            {
                LOG_ERR("Failed to list files: {}. code: {} message: {} category: {}",
                    ex.what(),
                    ex.code().value(),
                    ex.code().message(),
                    ex.code().category().name());
                return {};
            }
        }
    }
}


namespace eu::editor
{
    void
    FileList::add_directory
    (
        const std::string& directory
    )
    {
        auto listed_files = internal::list_files(directory);
        LOG_INFO("Found {} files in {}", listed_files.size(), directory);
        for(const auto& relative_file: listed_files)
        {
            if(relative_file.is_regular_file() == false) { continue; }
            const auto file = relative_file.path();
            const auto my_ext = file.extension().string();
            const auto found_ext = std::find
            (
                extensions.begin(),
                extensions.end(),
                my_ext
            );
            const auto has_ext = found_ext != extensions.end();
            if(has_ext)
            {
                files.emplace_back(file.string());
            }
        }
    }


    bool
    FileList::has_more_files() const
    {
        return !files.empty();
    }


    std::string
    FileList::get_next_file()
    {
        ASSERT(!files.empty());
        ASSERTX(index < files.size(), index, files.size());
        const auto ret = files[index];
        
        index += 1;
        if(index >= files.size())
        {
            files.clear();
            index = 0;
        }

        return ret;
    }
}
