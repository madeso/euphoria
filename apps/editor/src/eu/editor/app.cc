// todo(Gustav): look into glad support
#define SDL_FUNCTION_POINTER_IS_VOID_POINTER

#include "SDL.h"

#include <cassert>
#include <string>

#include "OpenSans-Regular.ttf.h"

#include "eu/render/canvas.h"
#include "eu/render/state.h"
#include "eu/render/font.h"
#include "eu/render/opengl_utils.h"
#include "eu/render/io.h"

#include "dear_imgui/imgui.h"
#include "dear_imgui/imgui_internal.h"

#include "dear_imgui/backends/imgui_impl_sdl3.h"
#include "dear_imgui/backends/imgui_impl_opengl3.h"

#include "eu/imgui/ui.h"
#include "eu/imgui/init.h"


#include "eu/core/scurve.h"


#include "eu/editor/app.h"

#include "eu/io/file.h"
#include "eu/render/assets.h"
#include "eu/render/camera.h"
#include "eu/render/renderer.h"


namespace
{
    namespace internal
    {
        using namespace eu;


        void custom_widgets_demo()
        {
            if (auto prop = eu::imgui::PropTable::Begin())
            {
                static std::string text;
                static auto rot = eu::Ypr{ .yaw = eu::no_rotation, .pitch = eu::no_rotation, .roll = eu::no_rotation };
                static auto vec = eu::v3{ 0.1f, 5.0f, 24.0f };
                static float gamma = 2.0f;
                static eu::Rui rui = { .right = 0.0f, .up = 0.0f, .in = 0.0f };
                static eu::m4 mat = eu::m4_identity;
                static eu::Rgb color = eu::colors::red_vermillion;

                prop.text("Text", "This is a text");
                prop.edit("Editable", &text);

                prop.readonly("Readonly text", "Some text");
                prop.readonly("Readonly Vec", vec);
                prop.readonly("Readonly Rot", rot);
                prop.simple_gamma_slider("Gamma", &gamma);

                prop.drag("Drag vec", &vec);
                prop.drag("Drag Rotation", &rot);
                prop.drag("Drag rui", &rui);

                prop.color("Color", &color);

                prop.transform(mat);
                prop.transform(&mat);
            }
        }
    }
}


namespace eu::editor
{

App::~App()
{
    destroy();
}

AppState App::create()
{
    const char* glsl_version = "#version 130";

    SDL_SetAppMetadata("Euphoria editor", "v0.1", "com.madeso.euphoria");

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) == false)
    {
        LOG_ERR("Error initializing SDL: {}", SDL_GetError());
        return AppState::exit_failure;
    }

    {
        const auto str = [](int version)
            {
                const auto major = SDL_VERSIONNUM_MAJOR(version);
                const auto minor = SDL_VERSIONNUM_MINOR(version);
                const auto micro = SDL_VERSIONNUM_MICRO(version);
                return fmt::format("{0}.{1}.{2}", major, minor, micro);
            };
        const int version_loaded = SDL_GetVersion();
        LOG_INFO("SDL {0} initialized with {1}", str(SDL_VERSION), str(version_loaded));
    }

    const auto app_scale = eu::imgui::calculate_app_scale();
    std::tie(window_width, window_height) = eu::imgui::rescale_window(1280, 720, app_scale);

#ifdef __APPLE__
    // GL 3.2 Core + GLSL 150
    const char* glsl_version = "#version 150";
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);	// Always required on Mac
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
#else
    // GL 3.0 + GLSL 130
    // const char* glsl_version = "#version 130";
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);  // was 0 in dear imgui example??
#endif

    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_ACCELERATED_VISUAL, 1);

    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);

    window = SDL_CreateWindow("Editor sample",
        window_width, window_height, SDL_WINDOW_OPENGL | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_RESIZABLE);
    if (window == nullptr)
    {
        LOG_ERR("Error creating window: {}", SDL_GetError());
        return AppState::exit_failure;
    }

    gl_context = SDL_GL_CreateContext(window);
    SDL_GetWindowSize(window, &window_width, &window_height);
    if (gl_context == nullptr) {
        LOG_ERR("Error creating gl context: {}", SDL_GetError());
        return AppState::exit_failure;
    }

    /* OpenGL setup */
    const int glad_result = gladLoadGLLoader(SDL_GL_GetProcAddress);
    if (glad_result == 0)
    {
        LOG_ERR("Failed to init glad, error: {0}", glad_result);
        return AppState::exit_failure;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    eu::imgui::setup_colors(); // ImGui::StyleColorsDark();
    ImGui_ImplSDL3_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init(glsl_version);

    {
        if (GLAD_GL_VERSION_1_0 != 0) {
            const std::string gl_vendor = reinterpret_cast<const char*>(glGetString(GL_VENDOR));
            const std::string gl_renderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
            const std::string gl_version = reinterpret_cast<const char*>(glGetString(GL_VERSION));
            LOG_INFO("OpenGL Vendor:   {0}", gl_vendor);
            LOG_INFO("OpenGL Renderer: {0}", gl_renderer);
            LOG_INFO("OpenGL Version:  {0}", gl_version);
        }

        if (GLAD_GL_VERSION_2_0 != 0) {
            const std::string gl_shading_language_version = reinterpret_cast<const char*>(glGetString(GL_SHADING_LANGUAGE_VERSION));
            LOG_INFO("Version GLSL:   {0}", gl_shading_language_version);
        }
    }

    if (GLAD_GL_VERSION_4_3 == 0)
    {
        LOG_ERR("OpenGL 4.3 not supported ({0}.{1} detected), aborting...", GLVersion.major, GLVersion.minor);
        return AppState::exit_failure;
    }

    {
        ImFontConfig config;
        config.FontDataOwnedByAtlas = false;
        // todo(Gustav): look into AddFontFromMemoryCompressedTTF
        const ImFont* font = io.Fonts->AddFontFromMemoryTTF(
            const_cast<void*>(static_cast<const void*>(OPENSANS_REGULAR_TTF_data)),
            OPENSANS_REGULAR_TTF_size,
            18.0f,
            &config
        );
        IM_ASSERT(font != nullptr);

        eu::imgui::setup_scale(app_scale);
    }

    states = std::make_unique<eu::render::State>();
    render = std::make_unique<eu::render::Render2>(states.get());


    assets = std::make_unique<eu::render::Assets>();

    assets->black = create_texture(SEND_DEBUG_LABEL_MANY("black") eu::core::color_from_rgba(0, 0, 0, 255), eu::render::ColorData::dont_care);
    assets->white = create_texture(SEND_DEBUG_LABEL_MANY("white") eu::core::color_from_rgba(255, 255, 255, 255), eu::render::ColorData::dont_care);

    assets->default_shader_source = render::load_shader("default_shader");
    assets->skybox_shader_source = render::load_shader("skybox");

    assets->pp_vert_glsl = eu::io::string_from_file("pp_vert.glsl");
    assets->pp_realize_frag_glsl = eu::io::string_from_file("pp_realize.frag.glsl");
    assets->pp_extract_frag_glsl = eu::io::string_from_file("pp_extract.frag.glsl");
    assets->pp_ping_pong_blur_frag_glsl = eu::io::string_from_file("pp_ping_pong_blur.frag.glsl");

    renderer = std::make_unique<eu::render::Renderer>(states.get(), assets.get(), eu::render::RenderSettings{});
    if (renderer->is_loaded() == false)
    {
        return AppState::exit_failure;
    }

    render_world = std::make_unique<eu::render::World>();
    effects = std::make_unique<eu::render::EffectStack>();

    time = std::make_unique<eu::window::Time>();

    LOG_INFO("Editor started");
    return AppState::continue_running;
}

AppState App::on_event(const SDL_Event& ev)
{
    ImGui_ImplSDL3_ProcessEvent(&ev);
    switch (ev.type)
    {
    case SDL_EVENT_WINDOW_RESIZED:
        LOG_INFO("Resized");
        SDL_GetWindowSize(window, &window_width, &window_height);
        break;
    case SDL_EVENT_QUIT:
        return AppState::exit_ok;
    default:
        // ignore other events
        break;
    }

    return AppState::continue_running;
}

AppState App::iterate()
{
    const auto dt = time->calculate();

    eu::imgui::setup_colors();

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    if (show_demo_window)
    {
        ImGui::ShowDemoWindow(&show_demo_window);
    }

    if (ImGui::Begin("Demo"))
    {
        static eu::v3 pos = { 0,0,0 };
        static eu::v3 rot = { 0, 0, 0 };
        static eu::v3 scale = { 1, 1, 1 };

        static float roughness = 0.35f;
        static float metallic = 0.85f;
        static float normal_intensity = 1.20f;

        static bool is_trigger = false;
        static eu::v3 center = {0, 0, 0};
        static eu::v3 size = { 0, 0, 0 };

        static bool enabled = true;
        if (const auto prop = eu::imgui::PropTable::Begin())
        {
            prop.check("Enabled", &enabled);
        }
        eu::imgui::begin_disabled(enabled);

        if (eu::imgui::header("TRANSFORM"))
        {
            if (const auto prop = eu::imgui::PropTable::Begin())
            {
                prop.drag("Position", &pos);
                prop.drag("Rotation", &rot);
                prop.drag("Scale", &scale);
            }
        }

        if (eu::imgui::header("MATERIAL"))
        {
            if (const auto prop = eu::imgui::PropTable::Begin())
            {
                prop.slider("Roughness", &roughness);
                prop.slider("Metallic", &metallic);
                prop.slider("Normal intensity", &normal_intensity, 0.0f, 2.0f);
            }
        }

        if (eu::imgui::header("BOX COLLIDER 3D"))
        {
            if (auto prop = eu::imgui::PropTable::Begin())
            {
                prop.check("Is Trigger", &is_trigger);
                prop.drag("Center", &center);
                prop.drag("Size", &size);
            }
        }

        if (eu::imgui::header("CUSTOM WIDGETS"))
        {
            internal::custom_widgets_demo();
        }

        if (eu::imgui::header("SCURVE"))
        {
            if (auto prop = eu::imgui::PropTable::Begin())
            {
                static eu::core::SCurve scurve;
                static eu::imgui::SCurveGuiState gui;

                prop.scurve("Default curve", &scurve, &gui, eu::imgui::FlipX::yes);
            }
        }

        eu::imgui::progress("Sample 1", roughness);
        eu::imgui::progress("Sample 2", metallic, eu::imgui::ProgressSize::small);
        eu::imgui::progress("Sample 3", std::nullopt);
        eu::imgui::progress("Sample 4", std::nullopt, eu::imgui::ProgressSize::small);

        eu::imgui::centered_button("Add component");

        eu::imgui::button("Generic action", eu::imgui::ButtonStyle::secondary);

        eu::imgui::button("Revert changes", eu::imgui::ButtonStyle::danger);
        ImGui::SameLine();
        eu::imgui::button("Apply ", eu::imgui::ButtonStyle::primary);

        eu::imgui::button("A", eu::imgui::ButtonStyle::toolbar);
        ImGui::SameLine();
        eu::imgui::button("B", eu::imgui::ButtonStyle::toolbar);
        ImGui::SameLine();
        eu::imgui::button("C", eu::imgui::ButtonStyle::toolbar);
        
        eu::imgui::end_disabled();
    }
    ImGui::End();

    {
        const eu::render::RenderCommand cmd{ .states = states.get(), .render = render.get(), .size = {.width = window_width, .height = window_height} };

        // render 3d world
        {
            const auto screen = eu::render::LayoutData{ .style = eu::render::ViewportStyle::extended, .requested_width = 800, .requested_height = 600 };
            cmd.clear(eu::colors::blue_sky, screen);
            auto layer = eu::render::with_layer3(cmd, screen);
            effects->update(dt);
            
            // todo(Gustav): update to use editor camera!
            const eu::render::Camera camera;

            effects->render(eu::render::PostProcArg{
                .world = render_world.get(),
                .window_size = render::size_from_v2(layer.screen.get_size()),
                .final_rect = layer.screen,
                .camera = &camera,
                .renderer = renderer.get()
            });
        }
    }

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    SDL_GL_SwapWindow(window);

    return AppState::continue_running;
}

void App::destroy()
{
    render.reset();
    states.reset();

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();

    LOG_INFO("Shutting down");
    SDL_GL_DestroyContext(gl_context);
    gl_context = nullptr;

    SDL_DestroyWindow(window);
    window = nullptr;
    SDL_Quit();
}


}

