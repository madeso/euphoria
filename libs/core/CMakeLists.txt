###############################################################################
# core project

set(core_src
    src/eu/core/image.cc src/eu/core/image.h
    src/eu/core/color.cc src/eu/core/color.h
    src/eu/core/uniform_buffer.cc src/eu/core/uniform_buffer.h
    src/eu/core/loadedfont.cc src/eu/core/loadedfont.h
    src/eu/core/tablelayout.cc src/eu/core/tablelayout.h
    src/eu/core/utf8.cc src/eu/core/utf8.h
    src/eu/core/scurve.cc src/eu/core/scurve.h
    src/eu/core/ui.cc src/eu/core/ui.h

    src/eu/core/hash.h

    src/eu/core/geom.h src/eu/core/geom.cc
    src/eu/core/mesh.h src/eu/core/mesh.cc
    src/eu/core/geom.builder.cc src/eu/core/geom.builder.h
    src/eu/core/geom.extract.cc src/eu/core/geom.extract.h
    src/eu/core/vertex_layout.cc src/eu/core/vertex_layout.h

    src/eu/core/key.cc src/eu/core/key.h
    src/eu/core/stringutils.cc src/eu/core/stringutils.h
    src/eu/core/collisionmesh.cc src/eu/core/collisionmesh.h
    src/eu/core/intersection.cc src/eu/core/intersection.h
    src/eu/core/sphere.position.cc src/eu/core/sphere.position.h

    src/eu/core/camera.cc src/eu/core/camera.h
    src/eu/core/space.cc src/eu/core/space.h

    src/eu/core/mousebehaviour.cc src/eu/core/mousebehaviour.h
    src/eu/core/fpscontroller.cc src/eu/core/fpscontroller.h
    src/eu/core/easing.cc src/eu/core/easing.h
    src/eu/core/camera3.editor.cc src/eu/core/camera3.editor.h
    src/eu/core/sensitivity.cc src/eu/core/sensitivity.h
    src/eu/core/layer.cc src/eu/core/layer.h
    src/eu/core/plane.cc src/eu/core/plane.h


    src/eu/core/pch.private.h
)

source_group("" FILES ${core_src})
cmake_source_group()

set(src
    ${core_src}
)

add_library(core STATIC ${src})
target_precompile_headers(core PRIVATE src/eu/core/pch.private.h)

add_library(euph::core ALIAS core)
set_target_properties(core PROPERTIES FOLDER "Libraries")
target_include_directories(core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(core
    PUBLIC
        euph::assert
        euph::base
        external::stb_truetype
        embed::embed
    PRIVATE
        euph::project_options
        euph::project_warnings
)

###############################################################################
# test project

set(test_src
    src/eu/core/tablelayout.test.cc
    src/eu/core/scurve.test.cc
    src/eu/core/ui.test.cc
    src/eu/core/vertex_layout.test.cc
    src/eu/core/color.test.cc
    src/eu/core/uniform_buffer.test.cc
)
source_group("" FILES ${test_src})
cmake_source_group()
add_executable(core_test ${test_src} ${test_main_src})
target_precompile_headers(core_test PRIVATE src/eu/core/pch.private.h)
set_target_properties(core_test PROPERTIES FOLDER "Tests")
target_link_libraries(core_test
    PRIVATE
        euph::project_options
        euph::project_warnings
        euph::core
        euph::tests
)
catch_discover_tests(core_test)
