###############################################################################
# editor project

set(data
    ${EUPH_FONTS}/OpenSans-Regular.ttf
)

embed(embedded
    AS_BINARY
        ${data}
)

set(src
    src/eu/editor/main.cc
    src/eu/editor/icons.h

    src/eu/editor/tool.cc src/eu/editor/tool.h
    src/eu/editor/keyboardstate.cc src/eu/editor/keyboardstate.h
    src/eu/editor/toolstack.cc src/eu/editor/toolstack.h

    src/eu/editor/editor.cc src/eu/editor/editor.h
    src/eu/editor/tilelibrary.cc src/eu/editor/tilelibrary.h
    src/eu/editor/grid.cc src/eu/editor/grid.h
    src/eu/editor/filelist.cc src/eu/editor/filelist.h
    src/eu/editor/guizmo.cc src/eu/editor/guizmo.h
    src/eu/editor/app.cc src/eu/editor/app.h
    src/eu/editor/helptexthover.cc src/eu/editor/helptexthover.h
    
    src/eu/editor/tool_notool.cc src/eu/editor/tool_notool.h
    src/eu/editor/tool_placemeshonplane.cc src/eu/editor/tool_placemeshonplane.h

    

    src/eu/editor/pch.private.h
)
source_group("" FILES ${src})
source_group("data" FILES ${data})
source_group("data/generated" FILES ${embedded})
cmake_source_group()

# add_executable(editor WIN32 MACOSX_BUNDLE ${src})
add_executable(editor ${src} ${embedded})
target_include_directories(editor PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_precompile_headers(editor PRIVATE src/eu/editor/pch.private.h)
set_target_properties(editor PROPERTIES FOLDER "Applications")
target_include_directories(editor
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(editor
    PRIVATE
        euph::project_options
        euph::project_warnings
        euph::log
        euph::base
        euph::render
        external::dear_imgui
        euph::imgui
        euph::window
        external::opengl
        external::glad
        external::imguizmo
)

