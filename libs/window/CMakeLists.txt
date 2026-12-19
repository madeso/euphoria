###############################################################################
# window project

set(window_src
    src/eu/window/time.cc src/eu/window/time.h

    src/eu/window/pch.private.h
)

source_group("" FILES ${window_src})
cmake_source_group()

set(src
    ${window_src}
)

add_library(window STATIC ${src})
target_precompile_headers(window PRIVATE src/eu/window/pch.private.h)

add_library(euph::window ALIAS window)
set_target_properties(window PROPERTIES FOLDER "Libraries")
target_include_directories(window
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(window
    PUBLIC
        euph::assert
        euph::base
        euph::core
        external::sdl3
    PRIVATE
        euph::project_options
        euph::project_warnings
)
