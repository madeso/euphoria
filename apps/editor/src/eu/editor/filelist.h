#pragma once


namespace eu::editor
{
    struct FileList
    {
        void
        add_directory
        (
            const std::string& path
        );


        [[nodiscard]] bool
        has_more_files() const;


        std::string
        get_next_file();


        std::vector<std::string> extensions;
        std::vector<std::string> files;
        std::size_t index = 0;
    };
}
