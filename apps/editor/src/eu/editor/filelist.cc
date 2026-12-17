#include "eu/editor/filelist.h"

#include <algorithm>
#include <filesystem>

namespace
{
    namespace internal
    {
        auto list_files(const std::string& dir)
        {
            return std::filesystem::recursive_directory_iterator{ dir };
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
