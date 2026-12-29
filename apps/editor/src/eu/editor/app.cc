// todo(Gustav): look into glad support
#define SDL_FUNCTION_POINTER_IS_VOID_POINTER

#include "SDL.h"

#include <cassert>
#include <string>

#include "OpenSans-Regular.ttf.h"

#include "dear_imgui/imgui.h"
#include "dear_imgui/imgui_internal.h"
#include "dear_imgui/backends/imgui_impl_sdl3.h"
#include "dear_imgui/backends/imgui_impl_opengl3.h"


#include "eu/core/scurve.h"
#include "eu/core/camera.h"
#include "eu/core/collisionmesh.h"

#include "eu/render/assets.h"
#include "eu/render/renderer.h"
#include "eu/render/texture.file.h"
#include "eu/render/canvas.h"
#include "eu/render/state.h"
#include "eu/render/font.h"
#include "eu/render/opengl_utils.h"
#include "eu/render/io.h"

#include "eu/io/file.h"

#include "eu/imgui/ui.h"
#include "eu/imgui/init.h"

#include "eu/editor/app.h"
#include "eu/editor/guizmo.h"
#include "eu/editor/icons.h"
#include "eu/editor/tilelibrary.h"
#include "eu/editor/tool_notool.h"
#include "eu/editor/tool_placemeshonplane.h"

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



App::App()
{
    editor_camera.parent = this;

    editor_camera.fps.position.y = 5.0f;
    editor_camera.fps.position.z = 10.0f;
    for (int camera_index = 0; camera_index < core::EditorCamera3::max_stored_index; camera_index += 1)
    {
        editor_camera.save_camera(camera_index);
    }

    pending_files.extensions = std::vector<std::string>
    {
        ".glb"
        // ".obj",
        // ".fbx"
    };
}

void
enable_char_event(SDL_Window* window, bool enable)
{
    if (enable)
    {
        SDL_StartTextInput(window);
    }
    else
    {
        SDL_StopTextInput(window);
    }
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
    guizmo::setup();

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

    effects = std::make_unique<eu::render::EffectStack>();
    texture_cache = std::make_unique<render::TextureCache>();

    time = std::make_unique<eu::window::Time>();

    // new code
    tile_library = std::make_unique<TileLibrary>();

    world = std::make_unique<render::World>();

    editor = std::make_unique<Editor>(&grid_data, world.get(), tile_library.get());
    editor->tools.push_tool(std::make_shared<ToolNoTool>(this));

    update_grid();

    enable_char_event(window, true);

    add_library("world");
    add_library("FBX");
    add_library("Models");

    LOG_INFO("Editor started");
    return AppState::continue_running;
}


core::Key key_from_sdl(SDL_Keycode c)
{
    switch (c)
    {
        case SDLK_UNKNOWN:               return core::Key::unknown;
        case SDLK_RETURN:               return core::Key::return_key;
        case SDLK_ESCAPE:               return core::Key::escape;
        case SDLK_BACKSPACE:            return core::Key::backspace;
        case SDLK_TAB:                  return core::Key::tab;
        case SDLK_SPACE:                return core::Key::space;
        case SDLK_EXCLAIM:              return core::Key::exclaim;
        case SDLK_DBLAPOSTROPHE:        return core::Key::quotedbl;
        case SDLK_HASH:                 return core::Key::hash;
        case SDLK_DOLLAR:               return core::Key::dollar;
        case SDLK_PERCENT:              return core::Key::percent;
        case SDLK_AMPERSAND:            return core::Key::ampersand;
        case SDLK_APOSTROPHE:           return core::Key::apostrophe;
        case SDLK_LEFTPAREN:            return core::Key::leftparen;
        case SDLK_RIGHTPAREN:           return core::Key::rightparen;
        case SDLK_ASTERISK:             return core::Key::asterisk;
        case SDLK_PLUS:                 return core::Key::plus;
        case SDLK_COMMA:                return core::Key::comma;
        case SDLK_MINUS:                return core::Key::minus;
        case SDLK_PERIOD:               return core::Key::period;
        case SDLK_SLASH:                return core::Key::slash;
        case SDLK_0:                    return core::Key::num_0;
        case SDLK_1:                    return core::Key::num_1;
        case SDLK_2:                    return core::Key::num_2;
        case SDLK_3:                    return core::Key::num_3;
        case SDLK_4:                    return core::Key::num_4;
        case SDLK_5:                    return core::Key::num_5;
        case SDLK_6:                    return core::Key::num_6;
        case SDLK_7:                    return core::Key::num_7;
        case SDLK_8:                    return core::Key::num_8;
        case SDLK_9:                    return core::Key::num_9;
        case SDLK_COLON:                return core::Key::colon;
        case SDLK_SEMICOLON:            return core::Key::semicolon;
        case SDLK_LESS:                 return core::Key::less;
        case SDLK_EQUALS:               return core::Key::equals;
        case SDLK_GREATER:              return core::Key::greater;
        case SDLK_QUESTION:             return core::Key::question;
        case SDLK_AT:                   return core::Key::at;
        case SDLK_LEFTBRACKET:          return core::Key::leftbracket;
        case SDLK_BACKSLASH:            return core::Key::backslash;
        case SDLK_RIGHTBRACKET:         return core::Key::rightbracket;
        case SDLK_CARET:                return core::Key::caret;
        case SDLK_UNDERSCORE:           return core::Key::underscore;
        case SDLK_GRAVE:                return core::Key::grave;
        case SDLK_A:                    return core::Key::a;
        case SDLK_B:                    return core::Key::b;
        case SDLK_C:                    return core::Key::c;
        case SDLK_D:                    return core::Key::d;
        case SDLK_E:                    return core::Key::e;
        case SDLK_F:                    return core::Key::f;
        case SDLK_G:                    return core::Key::g;
        case SDLK_H:                    return core::Key::h;
        case SDLK_I:                    return core::Key::i;
        case SDLK_J:                    return core::Key::j;
        case SDLK_K:                    return core::Key::k;
        case SDLK_L:                    return core::Key::l;
        case SDLK_M:                    return core::Key::m;
        case SDLK_N:                    return core::Key::n;
        case SDLK_O:                    return core::Key::o;
        case SDLK_P:                    return core::Key::p;
        case SDLK_Q:                    return core::Key::q;
        case SDLK_R:                    return core::Key::r;
        case SDLK_S:                    return core::Key::s;
        case SDLK_T:                    return core::Key::t;
        case SDLK_U:                    return core::Key::u;
        case SDLK_V:                    return core::Key::v;
        case SDLK_W:                    return core::Key::w;
        case SDLK_X:                    return core::Key::x;
        case SDLK_Y:                    return core::Key::y;
        case SDLK_Z:                    return core::Key::z;
        case SDLK_LEFTBRACE:            return core::Key::leftbrace;
        case SDLK_PIPE:                 return core::Key::pipe;
        case SDLK_RIGHTBRACE:           return core::Key::rightbrace;
        case SDLK_TILDE:                return core::Key::tilde;
        case SDLK_DELETE:               return core::Key::delete_key;
        case SDLK_PLUSMINUS:            return core::Key::plusminus;
        case SDLK_CAPSLOCK:             return core::Key::capslock;
        case SDLK_F1:                   return core::Key::f1;
        case SDLK_F2:                   return core::Key::f2;
        case SDLK_F3:                   return core::Key::f3;
        case SDLK_F4:                   return core::Key::f4;
        case SDLK_F5:                   return core::Key::f5;
        case SDLK_F6:                   return core::Key::f6;
        case SDLK_F7:                   return core::Key::f7;
        case SDLK_F8:                   return core::Key::f8;
        case SDLK_F9:                   return core::Key::f9;
        case SDLK_F10:                  return core::Key::f10;
        case SDLK_F11:                  return core::Key::f11;
        case SDLK_F12:                  return core::Key::f12;
        case SDLK_PRINTSCREEN:          return core::Key::printscreen;
        case SDLK_SCROLLLOCK:           return core::Key::scrolllock;
        case SDLK_PAUSE:                return core::Key::pause;
        case SDLK_INSERT:               return core::Key::insert;
        case SDLK_HOME:                 return core::Key::home;
        case SDLK_PAGEUP:               return core::Key::pageup;
        case SDLK_END:                  return core::Key::end;
        case SDLK_PAGEDOWN:             return core::Key::pagedown;
        case SDLK_RIGHT:                return core::Key::right;
        case SDLK_LEFT:                 return core::Key::left;
        case SDLK_DOWN:                 return core::Key::down;
        case SDLK_UP:                   return core::Key::up;
        case SDLK_NUMLOCKCLEAR:         return core::Key::numlockclear;
        case SDLK_KP_DIVIDE:            return core::Key::kp_divide;
        case SDLK_KP_MULTIPLY:          return core::Key::kp_multiply;
        case SDLK_KP_MINUS:             return core::Key::kp_minus;
        case SDLK_KP_PLUS:              return core::Key::kp_plus;
        case SDLK_KP_ENTER:             return core::Key::kp_enter;
        case SDLK_KP_1:                 return core::Key::kp_1;
        case SDLK_KP_2:                 return core::Key::kp_2;
        case SDLK_KP_3:                 return core::Key::kp_3;
        case SDLK_KP_4:                 return core::Key::kp_4;
        case SDLK_KP_5:                 return core::Key::kp_5;
        case SDLK_KP_6:                 return core::Key::kp_6;
        case SDLK_KP_7:                 return core::Key::kp_7;
        case SDLK_KP_8:                 return core::Key::kp_8;
        case SDLK_KP_9:                 return core::Key::kp_9;
        case SDLK_KP_0:                 return core::Key::kp_0;
        case SDLK_KP_PERIOD:            return core::Key::kp_period;
        case SDLK_APPLICATION:          return core::Key::application;
        case SDLK_POWER:                return core::Key::power;
        case SDLK_KP_EQUALS:            return core::Key::kp_equals;
        case SDLK_F13:                  return core::Key::f13;
        case SDLK_F14:                  return core::Key::f14;
        case SDLK_F15:                  return core::Key::f15;
        case SDLK_F16:                  return core::Key::f16;
        case SDLK_F17:                  return core::Key::f17;
        case SDLK_F18:                  return core::Key::f18;
        case SDLK_F19:                  return core::Key::f19;
        case SDLK_F20:                  return core::Key::f20;
        case SDLK_F21:                  return core::Key::f21;
        case SDLK_F22:                  return core::Key::f22;
        case SDLK_F23:                  return core::Key::f23;
        case SDLK_F24:                  return core::Key::f24;
        case SDLK_EXECUTE:              return core::Key::execute;
        case SDLK_HELP:                 return core::Key::help;
        case SDLK_MENU:                 return core::Key::menu;
        case SDLK_SELECT:               return core::Key::select;
        case SDLK_STOP:                 return core::Key::stop;
        case SDLK_AGAIN:                return core::Key::again;
        case SDLK_UNDO:                 return core::Key::undo;
        case SDLK_CUT:                  return core::Key::cut;
        case SDLK_COPY:                 return core::Key::copy;
        case SDLK_PASTE:                return core::Key::paste;
        case SDLK_FIND:                 return core::Key::find;
        case SDLK_MUTE:                 return core::Key::mute;
        case SDLK_VOLUMEUP:             return core::Key::volumeup;
        case SDLK_VOLUMEDOWN:           return core::Key::volumedown;
        case SDLK_KP_COMMA:             return core::Key::kp_comma;
        case SDLK_KP_EQUALSAS400:       return core::Key::kp_equalsas400;
        case SDLK_ALTERASE:             return core::Key::alterase;
        case SDLK_SYSREQ:               return core::Key::sysreq;
        case SDLK_CANCEL:               return core::Key::cancel;
        case SDLK_CLEAR:                return core::Key::clear;
        case SDLK_PRIOR:                return core::Key::prior;
        case SDLK_RETURN2:              return core::Key::return2;
        case SDLK_SEPARATOR:            return core::Key::separator;
        case SDLK_OUT:                  return core::Key::out;
        case SDLK_OPER:                 return core::Key::oper;
        case SDLK_CLEARAGAIN:           return core::Key::clearagain;
        case SDLK_CRSEL:                return core::Key::crsel;
        case SDLK_EXSEL:                return core::Key::exsel;
        case SDLK_KP_00:                return core::Key::kp_00;
        case SDLK_KP_000:               return core::Key::kp_000;
        case SDLK_THOUSANDSSEPARATOR:   return core::Key::thousandsseparator;
        case SDLK_DECIMALSEPARATOR:     return core::Key::decimalseparator;
        case SDLK_CURRENCYUNIT:         return core::Key::currencyunit;
        case SDLK_CURRENCYSUBUNIT:      return core::Key::currencysubunit;
        case SDLK_KP_LEFTPAREN:         return core::Key::kp_leftparen;
        case SDLK_KP_RIGHTPAREN:        return core::Key::kp_rightparen;
        case SDLK_KP_LEFTBRACE:         return core::Key::kp_leftbrace;
        case SDLK_KP_RIGHTBRACE:        return core::Key::kp_rightbrace;
        case SDLK_KP_TAB:               return core::Key::kp_tab;
        case SDLK_KP_BACKSPACE:         return core::Key::kp_backspace;
        case SDLK_KP_A:                 return core::Key::kp_a;
        case SDLK_KP_B:                 return core::Key::kp_b;
        case SDLK_KP_C:                 return core::Key::kp_c;
        case SDLK_KP_D:                 return core::Key::kp_d;
        case SDLK_KP_E:                 return core::Key::kp_e;
        case SDLK_KP_F:                 return core::Key::kp_f;
        case SDLK_KP_XOR:               return core::Key::kp_xor;
        case SDLK_KP_POWER:             return core::Key::kp_power;
        case SDLK_KP_PERCENT:           return core::Key::kp_percent;
        case SDLK_KP_LESS:              return core::Key::kp_less;
        case SDLK_KP_GREATER:           return core::Key::kp_greater;
        case SDLK_KP_AMPERSAND:         return core::Key::kp_ampersand;
        case SDLK_KP_DBLAMPERSAND:      return core::Key::kp_dblampersand;
        case SDLK_KP_VERTICALBAR:       return core::Key::kp_verticalbar;
        case SDLK_KP_DBLVERTICALBAR:    return core::Key::kp_dblverticalbar;
        case SDLK_KP_COLON:             return core::Key::kp_colon;
        case SDLK_KP_HASH:              return core::Key::kp_hash;
        case SDLK_KP_SPACE:             return core::Key::kp_space;
        case SDLK_KP_AT:                return core::Key::kp_at;
        case SDLK_KP_EXCLAM:            return core::Key::kp_exclam;
        case SDLK_KP_MEMSTORE:          return core::Key::kp_memstore;
        case SDLK_KP_MEMRECALL:         return core::Key::kp_memrecall;
        case SDLK_KP_MEMCLEAR:          return core::Key::kp_memclear;
        case SDLK_KP_MEMADD:            return core::Key::kp_memadd;
        case SDLK_KP_MEMSUBTRACT:       return core::Key::kp_memsubtract;
        case SDLK_KP_MEMMULTIPLY:       return core::Key::kp_memmultiply;
        case SDLK_KP_MEMDIVIDE:         return core::Key::kp_memdivide;
        case SDLK_KP_PLUSMINUS:         return core::Key::kp_plusminus;
        case SDLK_KP_CLEAR:             return core::Key::kp_clear;
        case SDLK_KP_CLEARENTRY:        return core::Key::kp_clearentry;
        case SDLK_KP_BINARY:            return core::Key::kp_binary;
        case SDLK_KP_OCTAL:             return core::Key::kp_octal;
        case SDLK_KP_DECIMAL:           return core::Key::kp_decimal;
        case SDLK_KP_HEXADECIMAL:       return core::Key::kp_hexadecimal;
        case SDLK_LCTRL:                return core::Key::lctrl;
        case SDLK_LSHIFT:               return core::Key::lshift;
        case SDLK_LALT:                 return core::Key::lalt;
        case SDLK_LGUI:                 return core::Key::lgui;
        case SDLK_RCTRL:                return core::Key::rctrl;
        case SDLK_RSHIFT:               return core::Key::rshift;
        case SDLK_RALT:                 return core::Key::ralt;
        case SDLK_RGUI:                 return core::Key::rgui;
        case SDLK_MODE:                 return core::Key::mode;
        case SDLK_SLEEP:                return core::Key::sleep;
        case SDLK_WAKE:                 return core::Key::wake;
        case SDLK_CHANNEL_INCREMENT:    return core::Key::channel_increment;
        case SDLK_CHANNEL_DECREMENT:    return core::Key::channel_decrement;
        case SDLK_MEDIA_PLAY:           return core::Key::media_play;
        case SDLK_MEDIA_PAUSE:          return core::Key::media_pause;
        case SDLK_MEDIA_RECORD:         return core::Key::media_record;
        case SDLK_MEDIA_FAST_FORWARD:   return core::Key::media_fast_forward;
        case SDLK_MEDIA_REWIND:         return core::Key::media_rewind;
        case SDLK_MEDIA_NEXT_TRACK:     return core::Key::media_next_track;
        case SDLK_MEDIA_PREVIOUS_TRACK: return core::Key::media_previous_track;
        case SDLK_MEDIA_STOP:           return core::Key::media_stop;
        case SDLK_MEDIA_EJECT:          return core::Key::media_eject;
        case SDLK_MEDIA_PLAY_PAUSE:     return core::Key::media_play_pause;
        case SDLK_MEDIA_SELECT:         return core::Key::media_select;
        case SDLK_AC_NEW:               return core::Key::ac_new;
        case SDLK_AC_OPEN:              return core::Key::ac_open;
        case SDLK_AC_CLOSE:             return core::Key::ac_close;
        case SDLK_AC_EXIT:              return core::Key::ac_exit;
        case SDLK_AC_SAVE:              return core::Key::ac_save;
        case SDLK_AC_PRINT:             return core::Key::ac_print;
        case SDLK_AC_PROPERTIES:        return core::Key::ac_properties;
        case SDLK_AC_SEARCH:            return core::Key::ac_search;
        case SDLK_AC_HOME:              return core::Key::ac_home;
        case SDLK_AC_BACK:              return core::Key::ac_back;
        case SDLK_AC_FORWARD:           return core::Key::ac_forward;
        case SDLK_AC_STOP:              return core::Key::ac_stop;
        case SDLK_AC_REFRESH:           return core::Key::ac_refresh;
        case SDLK_AC_BOOKMARKS:         return core::Key::ac_bookmarks;
        case SDLK_SOFTLEFT:             return core::Key::softleft;
        case SDLK_SOFTRIGHT:            return core::Key::softright;
        case SDLK_CALL:                 return core::Key::call;
        case SDLK_ENDCALL:              return core::Key::endcall;
        case SDLK_LEFT_TAB:             return core::Key::left_tab;
        case SDLK_LEVEL5_SHIFT:         return core::Key::level5_shift;
        case SDLK_MULTI_KEY_COMPOSE:    return core::Key::multi_key_compose;
        case SDLK_LMETA:                return core::Key::lmeta;
        case SDLK_RMETA:                return core::Key::rmeta;
        case SDLK_LHYPER:               return core::Key::lhyper;
        case SDLK_RHYPER:               return core::Key::rhyper;
        default:
            return core::Key::invalid;
    }
}

core::MouseButton mouse_button_from_sdl(SDL_MouseButtonEvent e)
{
    switch (e.button)
    {
    case SDL_BUTTON_LEFT: return core::MouseButton::left;
    case SDL_BUTTON_MIDDLE: return core::MouseButton::middle;
    case SDL_BUTTON_RIGHT: return core::MouseButton::right;
    case SDL_BUTTON_X1: return core::MouseButton::x1;
    case SDL_BUTTON_X2: return core::MouseButton::x2;
    default:
        return core::MouseButton::invalid;
    }
}

AppState App::on_event(const SDL_Event& ev)
{
    ImGui_ImplSDL3_ProcessEvent(&ev);

    auto& io = ImGui::GetIO();
    const auto forward_keyboard = io.WantCaptureKeyboard == false;
    const auto forward_mouse = io.WantCaptureMouse == false;

    switch (ev.type)
    {
    case SDL_EVENT_WINDOW_RESIZED:
        LOG_INFO("Resized");
        SDL_GetWindowSize(window, &window_width, &window_height);
        break;
    case SDL_EVENT_QUIT:
        return AppState::exit_ok;

    case SDL_EVENT_MOUSE_MOTION:
    {
        const auto mouse_position = v2
        (
            ev.motion.x,
            window_height - ev.motion.y
        );
        const auto mouse_movement = v2
        (
            ev.motion.xrel,
            ev.motion.yrel
        );
        on_mouse_movement(mouse_position, mouse_movement, forward_mouse);
    }
    break;

    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
    {
        const auto key = key_from_sdl(ev.key.key);
        const bool down = ev.type == SDL_EVENT_KEY_DOWN;
        on_key(key, down, forward_keyboard);
    }
    break;

    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
    {
        const auto button = mouse_button_from_sdl(ev.button);
        const bool down = ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
        on_mouse_button(button, down, forward_mouse);
    }
    break;

    case SDL_EVENT_MOUSE_WHEEL:
        on_mouse_wheel(ev, forward_mouse);
        break;

    default:
        // ignore other events
        break;
    }

    return AppState::continue_running;
}

AppState App::iterate()
{
    const auto dt = time->calculate();

    // todo(Gustav): improve when to display hover text...
    help_hover.update(ImGui::GetHoveredID() != 0, dt);


    if (compiled_camera.has_value())
    {
        editor_camera.update
        (
            shift_down,
            editor->mouse,
            *compiled_camera,
            editor->viewport,
            dt
        );
    }

    editor->tools.perform_tools();

    editor->update();

    if (pending_files.has_more_files())
    {
        const auto file = pending_files.get_next_file();
        tile_library->add_file(file, renderer->default_geom_layout(), renderer.get(), texture_cache.get());
    }

    eu::imgui::setup_colors();

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    guizmo::begin();

    run_demo();

    process_imgui(!immersive_mode);

    camera.world_from_view = core::Camera::Create_Camera_Matrix(editor_camera.fps.position, editor_camera.fps.get_rotation());

    effects->update(dt);
    render_viewport();

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    SDL_GL_SwapWindow(window);

    if (running == false)
    {
        return AppState::exit_ok;
    }

    return AppState::continue_running;
}


void
App::render_viewport()
{
    draw_grid();

    {
        const auto window_size = Size { .width = window_width, .height = window_height };
        const eu::render::RenderCommand cmd{ .states = states.get(), .render = render.get(), .size = window_size };

        // render 3d world
        {
            const auto screen = eu::core::LayoutData{ .style = eu::core::ViewportStyle::extended, .requested_width = 800, .requested_height = 600 };
            cmd.clear(eu::colors::blue_sky, screen);
            auto layer = eu::render::with_layer3(cmd, screen);

            const auto cc = core::compile_camera(camera, window_size);
            editor->camera = cc;
            editor->viewport = layer;
            compiled_camera = cc;

            effects->render(eu::render::PostProcArg{
                .world = world.get(),
                .window_size = render::size_from_v2(layer.screen.get_size()),
                .final_rect = layer.screen,
                .camera = &camera,
                .renderer = renderer.get()
                });
        }
    }
}

void App::run_demo()
{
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
        static eu::v3 center = { 0, 0, 0 };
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



std::optional<v3> EditorCamera3::raycast(const nr3& ray)
{
    ASSERT(parent != nullptr);

    const auto closest_point_on_mesh = parent->editor->raycast_closest_point(ray);
    if (closest_point_on_mesh) { return *closest_point_on_mesh; }

    const auto ground = core::Plane::From_Normal_And_Point
    (
        kk::y_axis, zero3f
    );

    const auto where = core::get_intersection(ray, ground);
    if (where > 0)
    {
        return ray.get_point(where);
    }

    return std::nullopt;
}



void
App::add_library(const std::string& path)
{
    pending_files.add_directory(path);
}


void
add_single_grid_line
(
    render::DebugRender* def,
    float size,
    float x,
    const Rgb& color
)
{
    def->add_line(v3{ x, 0, -size }, v3{ x, 0, size }, color);
    def->add_line(v3{ -size, 0, x }, v3{ size, 0, x }, color);
    def->add_line(v3{ -x, 0, -size }, v3{ -x, 0, size }, color);
    def->add_line(v3{ -size, 0, -x }, v3{ size, 0, -x }, color);
}

void App::update_grid()
{
}

void App::draw_grid()
{
    constexpr auto smallest_step = 0.01f;
    constexpr auto small_color = colors::gray;
    constexpr auto big_color = colors::black;
    constexpr auto x_color = colors::blue_sky;
    constexpr auto z_color = colors::red_vermillion;
    constexpr auto y_color = colors::yellow;

    if (grid_data.visible == false)
    {
        return;
    }

    const auto small_step = max(smallest_step, grid_data.small_step);
    const auto size = abs(float_from_int(grid_data.size) * grid_data.small_step);
    const auto normal = grid_data.normal;

    if (normal > 0)
    {
        renderer->debug.add_line(v3{ 0, 0, 0 }, v3{ 0, normal, 0 }, y_color);
    }

    for (int index = 0; index < grid_data.size; index += 1)
    {
        float x = small_step * float_from_int(index + 1);

        auto color = big_color;
        if (grid_data.big_step_interval > 1)
        {
            if (((index + 1) % grid_data.big_step_interval) != 0)
            {
                color = small_color;
            }
        }
        add_single_grid_line(&renderer->debug, size, x, color);
    }

    renderer->debug.add_line(v3{ -size, 0, 0 }, v3{ size, 0, 0 }, x_color);
    renderer->debug.add_line(v3{ 0, 0, -size }, v3{ 0, 0, size }, z_color);
}


KeyboardState
App::calculate_keyboard_state() const
{
    return
    {
        .ctrl = state_ctrl_left || state_ctrl_right,
        .shift = state_shift_left || state_shift_right,
        .alt = state_alt_left || state_alt_right,
    };
}


void
App::focus_selected()
{
    if (const auto sphere = editor->calculate_selected_bounding_sphere())
    {
        editor_camera.focus(*sphere, camera);
    }
}


void
App::on_mouse_movement(const v2& position, const v2& movement, bool forward_mouse)
{
    if (forward_mouse)
    {
        editor->mouse = position;

        if (mmb_down)
        {
            editor_camera.on_mouse_move(movement.x, movement.y);
        }
    }
}


void
App::on_key(core::Key key, bool down, bool forward_keyboard)
{
    if (forward_keyboard)
    {
        // update keyboard state
        switch (key)
        {
        case core::Key::lshift: state_shift_left = down; break;
        case core::Key::rshift: state_shift_right = down; break;
        case core::Key::lctrl: state_ctrl_left = down; break;
        case core::Key::rctrl: state_ctrl_right = down; break;
        case core::Key::lalt: state_alt_left = down; break;
        case core::Key::ralt: state_alt_right = down; break;
        default: break;
        }

        switch (key)
        {
        case core::Key::escape:
            if (down)
            {
                running = false;
            }
            break;

        case core::Key::tab:
            if (!down)
            {
                immersive_mode = !immersive_mode;
            }
            break;

        case core::Key::f:
            focus_selected();
            break;

        case core::Key::num_0: case core::Key::num_1:
        case core::Key::num_2: case core::Key::num_3:
        case core::Key::num_4: case core::Key::num_5:
        case core::Key::num_6: case core::Key::num_7:
        case core::Key::num_8: case core::Key::num_9:
        {
            const auto index = base_cast(key) - base_cast(core::Key::num_0);
            if (calculate_keyboard_state().ctrl)
            {
                editor_camera.save_camera(index);
            }
            else
            {
                editor_camera.load_camera(index);
            }
        }
        break;

        default:
            editor->on_key(key, down);
            break;
        }
    }

    if (mmb_down)
    {
        editor_camera.on_key(key, down);
    }

    switch (key)
    {
    case core::Key::lshift:
    case core::Key::rshift:
        shift_down = down;
        break;

    default:
        break;
    }
}


void App::on_mouse_button(core::MouseButton button, bool down, bool forward_mouse)
{
    if (forward_mouse)
    {
        editor->on_mouse
        (
            button,
            calculate_keyboard_state(),
            down
        );
    }

    switch (button)
    {
    case core::MouseButton::middle:
        mmb_down = down;
        if (mmb_down)
        {
            editor_camera.on_camera_start();
        }
        else
        {
            editor_camera.on_camera_stop();
        }
        break;
    default:
        break;
    }

    update_mouse();
}

void set_mouse_behaviour(SDL_Window* window, core::MouseBehaviour mb)
{
    switch (mb)
    {
    case core::MouseBehaviour::normal:
        SDL_SetWindowRelativeMouseMode(window, false);
        SDL_SetWindowMouseGrab(window, false);
        SDL_SetWindowKeyboardGrab(window, false);
        break;
    case core::MouseBehaviour::relative_only:
        SDL_SetWindowRelativeMouseMode(window, true);
        SDL_SetWindowMouseGrab(window, false);
        SDL_SetWindowKeyboardGrab(window, false);
        break;
    case core::MouseBehaviour::wrap_within_window:
        SDL_SetWindowRelativeMouseMode(window, false);
        SDL_SetWindowMouseGrab(window, true);
        SDL_SetWindowKeyboardGrab(window, true);
        break;
    default:
        DIE("invalid mouse behaviour");
    }
}

void
App::update_mouse()
{
    const auto suggested_mouse = editor_camera.get_mouse();
    if (current_mouse && *current_mouse == suggested_mouse)
    {
        return;
    }

    current_mouse = suggested_mouse;
    set_mouse_behaviour(window, suggested_mouse);
}


void
    App::on_mouse_wheel(const SDL_Event& e, bool forward_mouse)
{
    if (forward_mouse)
    {
        editor->on_scroll(v2(e.wheel.x, e.wheel.y));
        editor_camera.on_scroll(e.wheel.x, e.wheel.y);
    }
}

void App::guizmo
(
    bool is_translate, bool global_space,
    bool translate_x, bool translate_y, bool translate_z,
    bool rotate_x, bool rotate_y, bool rotate_z
)
{
    if (show_gizmo == false)
    {
        return;
    }

    if (compiled_camera.has_value())
    {
        editor->run_tools
        (
            is_translate, global_space, *compiled_camera,
            translate_x, translate_y, translate_z,
            rotate_x, rotate_y, rotate_z
        );
    }
}

void App::process_imgui(bool display_full)
{
    if (ImGui::BeginMainMenuBar())
    {
        on_main_menu();
    }
    ImGui::EndMainMenuBar();

    if (grid_window)
    {
        imgui::begin_fixed_overlay(imgui::Corner::top_left, "grid overlay", 10.0f, 30.0f);
        on_grid_window();
        ImGui::End();
    }

    if (camera_window)
    {
        imgui::begin_fixed_overlay(imgui::Corner::top_right, "camera overlay", 10.0f, 30.0f);

        constexpr auto popup_camera = "popup_camera";
        if (ImGui::Button(icons::camera_settings))
        {
            ImGui::OpenPopup(popup_camera);
        }

        if (ImGui::BeginPopup(popup_camera))
        {
            on_camera_window();
            ImGui::EndPopup();
        }

        ImGui::SameLine();

        constexpr auto camera_orbit = icons::camera_orbit;
        constexpr auto camera_fps = icons::camera_fps;

        if (ImGui::Button(editor_camera.is_camera_orbit() ? camera_orbit : camera_fps))
        {
            editor_camera.toggle_camera_orbit();
        }

        ImGui::End();
    }

    if (pending_files.has_more_files())
    {
        imgui::begin_fixed_overlay(imgui::Corner::bottom_left, "pending files");
        const auto frac = float_from_sizet(pending_files.index) / float_from_sizet(pending_files.files.size());
        imgui::progress("Loading tiles...", frac);
        ImGui::End();
    }

    if (display_full)
    {
        if (environment_window)
        {
            ImGui::Begin("Environment", &environment_window);
            on_environment_window();
            ImGui::End();
        }

        if (tiles_window)
        {
            ImGui::Begin("Tiles", &tiles_window);
            on_tile_window();
            ImGui::End();
        }

        if (lister_window)
        {
            ImGui::Begin("Lister", &lister_window);
            on_lister_window();
            ImGui::End();
        }

        if (preference_window)
        {
            ImGui::Begin("Preferences", &preference_window);
            on_preference_window();
            ImGui::End();
        }
    }
}


void
App::on_main_menu()
{
    if (ImGui::BeginMenu("File"))
    {
        if (ImGui::MenuItem("Exit", "Ctrl+Q"))
        {
            running = false;
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Window"))
    {
        ImGui::MenuItem("Environment", nullptr, &environment_window);
        ImGui::MenuItem("Camera", nullptr, &camera_window);
        ImGui::MenuItem("Tiles", nullptr, &tiles_window);
        ImGui::MenuItem("Grid", nullptr, &grid_window);
        ImGui::MenuItem("Lister", nullptr, &lister_window);
        ImGui::MenuItem("Preferences", nullptr, &preference_window);
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Camera"))
    {
        if (ImGui::BeginMenu("Save"))
        {
            for (int stored_index = 0; stored_index < core::EditorCamera3::max_stored_index; stored_index += 1)
            {
                const auto label = fmt::format("Save {}", stored_index);
                const auto shortcut = fmt::format("Ctrl+{}", stored_index);
                if (ImGui::MenuItem(label.c_str(), shortcut.c_str()))
                {
                    editor_camera.save_camera(stored_index);
                }
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Load"))
        {
            for (int stored_index = 0; stored_index < core::EditorCamera3::max_stored_index; stored_index += 1)
            {
                const auto label = fmt::format("Load {}", stored_index);
                const auto shortcut = fmt::to_string(stored_index);
                if (ImGui::MenuItem(label.c_str(), shortcut.c_str()))
                {
                    editor_camera.load_camera(stored_index);
                }
            }
            ImGui::EndMenu();
        }
        ImGui::EndMenu();
    }
}


void
App::on_lister_window()
{
    auto placed_meshes = editor->placed_meshes;
    if (placed_meshes.empty())
    {
        return;
    }

    if (ImGui::BeginListBox("Items"))
    {
        for (const auto& mesh : placed_meshes)
        {
            ASSERT(mesh->tile);
            ASSERT(mesh->tile);
            const auto p = mesh->actor->transform.get_translation();
            std::string display = fmt::format("{} {}", mesh->tile->name, p);
            if (ImGui::Selectable(display.c_str(), mesh->is_selected))
            {
                if (calculate_keyboard_state().ctrl == false)
                {
                    editor->set_all_selected(false);
                }
                mesh->is_selected = !mesh->is_selected;
            }
        }
        ImGui::EndListBox();
    }

    if (ImGui::Button("Select none"))
    {
        editor->set_all_selected(false);
    }
    ImGui::SameLine();
    if (ImGui::Button("Select all"))
    {
        editor->set_all_selected(true);
    }
}


void
App::on_environment_window()
{
    if (const auto prop = eu::imgui::PropTable::Begin())
    {
        prop.color("Ambient color", &world->lights.ambient_color);
        prop.drag("Ambient strength", &world->lights.ambient_strength);

        auto& lights = world->lights.directional_lights;
        bool has_lights = lights.size() == 1;
        const auto changed = prop.check("Directional light", &has_lights);
        if (changed)
        {
            lights.clear();
            if (has_lights)
            {
                render::DirectionalLight l;
                lights.emplace_back(l);
            }
        }
        if (has_lights)
        {
            prop.drag("Diffuse", &lights[0].diffuse_strength);
            prop.drag("Specular", &lights[0].specular_strength);
            prop.drag("Rotation", &lights[0].rotation);
        }
    }
#if 0
    world->lights.
    ImGui::Combo
    (
        "Type",
        reinterpret_cast<int*>(&world->light.light_type),
        "Directional\0Point\0Spot\0\0"
    );
    imgui::imgui_color_edit("Ambient", &world->light.ambient);
    imgui::imgui_color_edit("Diffuse", &world->light.diffuse);
    imgui::imgui_color_edit("Specular", &world->light.specular);
#endif
}


void
App::on_grid_window()
{
    constexpr auto uistep = 0.01f;
    constexpr auto uimin = 0.0f;
    constexpr auto uimax = 100.0f;
    bool dirty = false;


    const std::string str = fmt::format("{}", grid_data.small_step);
    constexpr auto popup_grid = "popup_grid";
    if (ImGui::Button(str.c_str()))
    {
        ImGui::OpenPopup(popup_grid);
    }

    if (ImGui::BeginPopup(popup_grid))
    {
        dirty = ImGui::DragFloat
        (
            "Snap interval",
            &grid_data.small_step,
            uistep,
            uimin,
            uimax
        ) || dirty;

        dirty = ImGui::DragInt
        (
            "Major line increment",
            &grid_data.big_step_interval
        ) || dirty;

        dirty = ImGui::DragFloat
        (
            "Normal size",
            &grid_data.normal,
            uistep,
            uimin,
            uimax
        ) || dirty;

        dirty = imgui::imgui_angle_slider
        (
            "angle snap",
            &grid_data.angle_snap,
            no_rotation,
            one_turn
        ) || dirty;

        dirty = ImGui::DragInt("lines on grid", &grid_data.size) || dirty;

        ImGui::EndPopup();
    }

    if
        (
            ImGui::Button
            (
                grid_data.visible
                ? icons::grid_on
                : icons::grid_off
            )
            )
    {
        grid_data.visible = !grid_data.visible;
        dirty = true;
    }
    show_help("Toggle the grid visibility.");

    if
        (
            ImGui::Button
            (
                grid_data.snap_enabled
                ? icons::snap_on
                : icons::snap_off
            )
            )
    {
        grid_data.snap_enabled = !grid_data.snap_enabled;
        dirty = true;
    }
    show_help("Toggle the grid snapping");

    if (dirty)
    {
        update_grid();
    }
}


void
App::on_camera_window()
{
    imgui::imgui_angle_slider
    (
        "Rotation (left/right)",
        &editor_camera.fps.rotation_angle
    );
    imgui::imgui_angle_slider
    (
        "Look (up/down)",
        &editor_camera.fps.look_angle,
        -quarter_turn,
        quarter_turn
    );
    ImGui::DragFloat3("Position", editor_camera.fps.position.get_data_ptr());
    ImGui::Spacing();
    auto sens = [](const char* label, core::Sensitivity* s)
        {
            ImGui::PushID(label);
            ImGui::Checkbox("##inverted", &s->inverted);
            ImGui::PopID();
            ImGui::SameLine();
            ImGui::DragFloat(label, &s->multiplier, 0.1f, 0.0f);
        };
    sens("Look Sensitivity", &editor_camera.fps.look_sensitivity);
    ImGui::DragFloat("Move speed", &editor_camera.fps.move_speed, 0.1f, 0.0f);

    ImGui::DragFloat("Zoom percent", &editor_camera.zoom_percent, 0.001f, 0.0f, 1.0f);
    ImGui::DragFloat("Max zoom change", &editor_camera.max_zoom_change);

    ImGui::Checkbox("Animate camera", &editor_camera.animate_camera);
    ImGui::DragFloat("Camera lerp time", &editor_camera.camera_lerp_time, 0.001f, 0.0f, 1.0f);

    imgui::imgui_combo("Lerp function", &editor_camera.lerp_function, core::easing::get_all_values());

    ImGui::Checkbox("Scroll in orbit", &editor_camera.scroll_in_orbit);
}


void
    App::on_tile_window()
{
    // if(!tile_library->tiles.empty())
    if (ImGui::Button(icons::tool_add) && !editor->is_busy())
    {
        if (editor->selected_tile == nullptr)
        {
            editor->selected_tile = tile_library->get_first_tile();
        }

        // todo(Gustav): add message if tile library is empty...

        if (editor->selected_tile)
        {
            editor->set_all_selected(false);
            auto placed = std::make_shared<PlacedMesh>();
            placed->tile = editor->selected_tile;
            placed->is_selected = true;
            placed->actor = make_mesh_instance
                (
                    placed->tile->mesh
                );
            world->meshes.emplace_back(placed->actor);
            editor->placed_meshes.emplace_back(placed);

            editor->tools.push_tool
            (
                std::make_shared<ToolPlaceMeshOnAPlane>(placed)
            );
        }
    }
    show_help("Place a new tile in the world");

    ImGui::SameLine();

    if (ImGui::Button(icons::tool_duplicate))
    {
        auto selected = editor->get_first_selected_or_null();
        if (selected != nullptr && !editor->is_busy())
        {
            editor->set_all_selected(false);
            auto placed = std::make_shared<PlacedMesh>();
            placed->tile = selected->tile;
            placed->is_selected = true;
            placed->actor = make_mesh_instance
                (
                    placed->tile->mesh
                );
            world->meshes.emplace_back(placed->actor);
            editor->placed_meshes.emplace_back(placed);

            editor->tools.push_tool
            (
                std::make_shared<ToolPlaceMeshOnAPlane>(placed)
            );
        }
    }
    show_help("Duplicate the selected tile.");

    ImGui::SameLine();

    if (ImGui::Button(icons::tools_place_mesh))
    {
        auto placed = editor->get_first_selected_or_null();
        if (placed != nullptr && !editor->is_busy())
        {
            editor->selected_tile = placed->tile;
            editor->tools.push_tool
            (
                std::make_shared<ToolPlaceMeshOnAPlane>(placed)
            );
        }
    }
    show_help("Place or replace selected tile on a new place.");

    editor->on_editor();
}


void
App::on_preference_window()
{
    constexpr const char* const help_styles_separated_by_zeros =
        "No help\0"
        "Help text\0"
        "Help marker\0"
        "Help text after time\0"
        ;
    ImGui::Combo("Help style", &help_style, help_styles_separated_by_zeros);
}

void
add_help_text_for_previous_widget(const char* desc)
{
    if (ImGui::IsItemHovered())
    {
        ImGui::BeginTooltip();
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
        ImGui::TextUnformatted(desc);
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

void
add_help_marker_for_previous_widget(const char* desc)
{
    ImGui::SameLine();
    ImGui::TextDisabled(icons::help_info);
    add_help_text_for_previous_widget(desc);
}

void App::show_help(const char* desc) const
{
    switch (help_style)
    {
    case 0:
        return;
    case 1:
        add_help_text_for_previous_widget(desc);
        break;
    case 2:
        add_help_marker_for_previous_widget(desc);
        break;
    case 3:
        if (help_hover.display_hover)
        {
            add_help_text_for_previous_widget(desc);
        }
        break;
    default:
        DIE("Invalid style");
        break;
    }
}


}
