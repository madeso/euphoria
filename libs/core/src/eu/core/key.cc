#include "eu/core/key.h"


#include <map>

#include "eu/core/stringutils.h"

namespace eu::core
{
    namespace
    {
        template <typename T>
        struct KeyNamer
        {
            explicit KeyNamer(T invalid)
                : invalid_key(invalid)
            {
                add(invalid_key, "<invalid>");
            }

            KeyNamer&
            add(T key, const std::string& name)
            {
                string_to_key.insert(std::make_pair(to_lower(name), key));
                key_to_string.insert(std::make_pair(key, name));

                return *this;
            }

            [[nodiscard]] std::string
            from_key_to_string(T key) const
            {
                auto r = key_to_string.find(key);
                if(r == key_to_string.end())
                {
                    return "Unknown";
                }
                else
                {
                    return r->second;
                }
            }

            [[nodiscard]] T
            from_string_to_key(const std::string& name) const
            {
                if(name.empty())
                {
                    return invalid_key;
                }
                auto r = string_to_key.find(to_lower(name));
                if(r == string_to_key.end())
                {
                    return invalid_key;
                }
                else
                {
                    return r->second;
                }
            }

            std::map<std::string, T> string_to_key;
            std::map<T, std::string> key_to_string;
            const T invalid_key;
        };

        const KeyNamer<Key>&
        all_keys()
        {
            static const KeyNamer<Key> keys =
                KeyNamer<Key>{Key::invalid}
                .add(Key::unknown, "unknown")
                .add(Key::return_key, "return_key")
                .add(Key::escape, "escape")
                .add(Key::backspace, "backspace")
                .add(Key::tab, "tab")
                .add(Key::space, "space")
                .add(Key::exclaim, "exclaim")
                .add(Key::quotedbl, "quotedbl")
                .add(Key::hash, "hash")
                .add(Key::dollar, "dollar")
                .add(Key::percent, "percent")
                .add(Key::ampersand, "ampersand")
                .add(Key::apostrophe, "apostrophe")
                .add(Key::leftparen, "leftparen")
                .add(Key::rightparen, "rightparen")
                .add(Key::asterisk, "asterisk")
                .add(Key::plus, "plus")
                .add(Key::comma, "comma")
                .add(Key::minus, "minus")
                .add(Key::period, "period")
                .add(Key::slash, "slash")
                .add(Key::num_0, "num_0")
                .add(Key::num_1, "num_1")
                .add(Key::num_2, "num_2")
                .add(Key::num_3, "num_3")
                .add(Key::num_4, "num_4")
                .add(Key::num_5, "num_5")
                .add(Key::num_6, "num_6")
                .add(Key::num_7, "num_7")
                .add(Key::num_8, "num_8")
                .add(Key::num_9, "num_9")
                .add(Key::colon, "colon")
                .add(Key::semicolon, "semicolon")
                .add(Key::less, "less")
                .add(Key::equals, "equals")
                .add(Key::greater, "greater")
                .add(Key::question, "question")
                .add(Key::at, "at")
                .add(Key::leftbracket, "leftbracket")
                .add(Key::backslash, "backslash")
                .add(Key::rightbracket, "rightbracket")
                .add(Key::caret, "caret")
                .add(Key::underscore, "underscore")
                .add(Key::grave, "grave")
                .add(Key::a, "a")
                .add(Key::b, "b")
                .add(Key::c, "c")
                .add(Key::d, "d")
                .add(Key::e, "e")
                .add(Key::f, "f")
                .add(Key::g, "g")
                .add(Key::h, "h")
                .add(Key::i, "i")
                .add(Key::j, "j")
                .add(Key::k, "k")
                .add(Key::l, "l")
                .add(Key::m, "m")
                .add(Key::n, "n")
                .add(Key::o, "o")
                .add(Key::p, "p")
                .add(Key::q, "q")
                .add(Key::r, "r")
                .add(Key::s, "s")
                .add(Key::t, "t")
                .add(Key::u, "u")
                .add(Key::v, "v")
                .add(Key::w, "w")
                .add(Key::x, "x")
                .add(Key::y, "y")
                .add(Key::z, "z")
                .add(Key::leftbrace, "leftbrace")
                .add(Key::pipe, "pipe")
                .add(Key::rightbrace, "rightbrace")
                .add(Key::tilde, "tilde")
                .add(Key::delete_key, "delete_key")
                .add(Key::plusminus, "plusminus")
                .add(Key::capslock, "capslock")
                .add(Key::f1, "f1")
                .add(Key::f2, "f2")
                .add(Key::f3, "f3")
                .add(Key::f4, "f4")
                .add(Key::f5, "f5")
                .add(Key::f6, "f6")
                .add(Key::f7, "f7")
                .add(Key::f8, "f8")
                .add(Key::f9, "f9")
                .add(Key::f10, "f10")
                .add(Key::f11, "f11")
                .add(Key::f12, "f12")
                .add(Key::printscreen, "printscreen")
                .add(Key::scrolllock, "scrolllock")
                .add(Key::pause, "pause")
                .add(Key::insert, "insert")
                .add(Key::home, "home")
                .add(Key::pageup, "pageup")
                .add(Key::end, "end")
                .add(Key::pagedown, "pagedown")
                .add(Key::right, "right")
                .add(Key::left, "left")
                .add(Key::down, "down")
                .add(Key::up, "up")
                .add(Key::numlockclear, "numlockclear")
                .add(Key::kp_divide, "kp_divide")
                .add(Key::kp_multiply, "kp_multiply")
                .add(Key::kp_minus, "kp_minus")
                .add(Key::kp_plus, "kp_plus")
                .add(Key::kp_enter, "kp_enter")
                .add(Key::kp_1, "kp_1")
                .add(Key::kp_2, "kp_2")
                .add(Key::kp_3, "kp_3")
                .add(Key::kp_4, "kp_4")
                .add(Key::kp_5, "kp_5")
                .add(Key::kp_6, "kp_6")
                .add(Key::kp_7, "kp_7")
                .add(Key::kp_8, "kp_8")
                .add(Key::kp_9, "kp_9")
                .add(Key::kp_0, "kp_0")
                .add(Key::kp_period, "kp_period")
                .add(Key::application, "application")
                .add(Key::power, "power")
                .add(Key::kp_equals, "kp_equals")
                .add(Key::f13, "f13")
                .add(Key::f14, "f14")
                .add(Key::f15, "f15")
                .add(Key::f16, "f16")
                .add(Key::f17, "f17")
                .add(Key::f18, "f18")
                .add(Key::f19, "f19")
                .add(Key::f20, "f20")
                .add(Key::f21, "f21")
                .add(Key::f22, "f22")
                .add(Key::f23, "f23")
                .add(Key::f24, "f24")
                .add(Key::execute, "execute")
                .add(Key::help, "help")
                .add(Key::menu, "menu")
                .add(Key::select, "select")
                .add(Key::stop, "stop")
                .add(Key::again, "again")
                .add(Key::undo, "undo")
                .add(Key::cut, "cut")
                .add(Key::copy, "copy")
                .add(Key::paste, "paste")
                .add(Key::find, "find")
                .add(Key::mute, "mute")
                .add(Key::volumeup, "volumeup")
                .add(Key::volumedown, "volumedown")
                .add(Key::kp_comma, "kp_comma")
                .add(Key::kp_equalsas400, "kp_equalsas400")
                .add(Key::alterase, "alterase")
                .add(Key::sysreq, "sysreq")
                .add(Key::cancel, "cancel")
                .add(Key::clear, "clear")
                .add(Key::prior, "prior")
                .add(Key::return2, "return2")
                .add(Key::separator, "separator")
                .add(Key::out, "out")
                .add(Key::oper, "oper")
                .add(Key::clearagain, "clearagain")
                .add(Key::crsel, "crsel")
                .add(Key::exsel, "exsel")
                .add(Key::kp_00, "kp_00")
                .add(Key::kp_000, "kp_000")
                .add(Key::thousandsseparator, "thousandsseparator")
                .add(Key::decimalseparator, "decimalseparator")
                .add(Key::currencyunit, "currencyunit")
                .add(Key::currencysubunit, "currencysubunit")
                .add(Key::kp_leftparen, "kp_leftparen")
                .add(Key::kp_rightparen, "kp_rightparen")
                .add(Key::kp_leftbrace, "kp_leftbrace")
                .add(Key::kp_rightbrace, "kp_rightbrace")
                .add(Key::kp_tab, "kp_tab")
                .add(Key::kp_backspace, "kp_backspace")
                .add(Key::kp_a, "kp_a")
                .add(Key::kp_b, "kp_b")
                .add(Key::kp_c, "kp_c")
                .add(Key::kp_d, "kp_d")
                .add(Key::kp_e, "kp_e")
                .add(Key::kp_f, "kp_f")
                .add(Key::kp_xor, "kp_xor")
                .add(Key::kp_power, "kp_power")
                .add(Key::kp_percent, "kp_percent")
                .add(Key::kp_less, "kp_less")
                .add(Key::kp_greater, "kp_greater")
                .add(Key::kp_ampersand, "kp_ampersand")
                .add(Key::kp_dblampersand, "kp_dblampersand")
                .add(Key::kp_verticalbar, "kp_verticalbar")
                .add(Key::kp_dblverticalbar, "kp_dblverticalbar")
                .add(Key::kp_colon, "kp_colon")
                .add(Key::kp_hash, "kp_hash")
                .add(Key::kp_space, "kp_space")
                .add(Key::kp_at, "kp_at")
                .add(Key::kp_exclam, "kp_exclam")
                .add(Key::kp_memstore, "kp_memstore")
                .add(Key::kp_memrecall, "kp_memrecall")
                .add(Key::kp_memclear, "kp_memclear")
                .add(Key::kp_memadd, "kp_memadd")
                .add(Key::kp_memsubtract, "kp_memsubtract")
                .add(Key::kp_memmultiply, "kp_memmultiply")
                .add(Key::kp_memdivide, "kp_memdivide")
                .add(Key::kp_plusminus, "kp_plusminus")
                .add(Key::kp_clear, "kp_clear")
                .add(Key::kp_clearentry, "kp_clearentry")
                .add(Key::kp_binary, "kp_binary")
                .add(Key::kp_octal, "kp_octal")
                .add(Key::kp_decimal, "kp_decimal")
                .add(Key::kp_hexadecimal, "kp_hexadecimal")
                .add(Key::lctrl, "lctrl")
                .add(Key::lshift, "lshift")
                .add(Key::lalt, "lalt")
                .add(Key::lgui, "lgui")
                .add(Key::rctrl, "rctrl")
                .add(Key::rshift, "rshift")
                .add(Key::ralt, "ralt")
                .add(Key::rgui, "rgui")
                .add(Key::mode, "mode")
                .add(Key::sleep, "sleep")
                .add(Key::wake, "wake")
                .add(Key::channel_increment, "channel_increment")
                .add(Key::channel_decrement, "channel_decrement")
                .add(Key::media_play, "media_play")
                .add(Key::media_pause, "media_pause")
                .add(Key::media_record, "media_record")
                .add(Key::media_fast_forward, "media_fast_forward")
                .add(Key::media_rewind, "media_rewind")
                .add(Key::media_next_track, "media_next_track")
                .add(Key::media_previous_track, "media_previous_track")
                .add(Key::media_stop, "media_stop")
                .add(Key::media_eject, "media_eject")
                .add(Key::media_play_pause, "media_play_pause")
                .add(Key::media_select, "media_select")
                .add(Key::ac_new, "ac_new")
                .add(Key::ac_open, "ac_open")
                .add(Key::ac_close, "ac_close")
                .add(Key::ac_exit, "ac_exit")
                .add(Key::ac_save, "ac_save")
                .add(Key::ac_print, "ac_print")
                .add(Key::ac_properties, "ac_properties")
                .add(Key::ac_search, "ac_search")
                .add(Key::ac_home, "ac_home")
                .add(Key::ac_back, "ac_back")
                .add(Key::ac_forward, "ac_forward")
                .add(Key::ac_stop, "ac_stop")
                .add(Key::ac_refresh, "ac_refresh")
                .add(Key::ac_bookmarks, "ac_bookmarks")
                .add(Key::softleft, "softleft")
                .add(Key::softright, "softright")
                .add(Key::call, "call")
                .add(Key::endcall, "endcall")
                .add(Key::left_tab, "left_tab")
                .add(Key::level5_shift, "level5_shift")
                .add(Key::multi_key_compose, "multi_key_compose")
                .add(Key::lmeta, "lmeta")
                .add(Key::rmeta, "rmeta")
                .add(Key::lhyper, "lhyper")
                .add(Key::rhyper, "rhyper")
                
                ;
            return keys;
        }

        const KeyNamer<MouseButton>&
        all_mouse_buttons()
        {
            static const KeyNamer<MouseButton> buttons =
                KeyNamer<MouseButton>{MouseButton::invalid}
                .add(MouseButton::left, "left")
                .add(MouseButton::middle, "middle")
                .add(MouseButton::right, "right")
                .add(MouseButton::x1, "x1")
                .add(MouseButton::x2, "x2")
                ;
            return buttons;
        }

    }

    std::string
    to_string(Key k)
    {
        return all_keys().from_key_to_string(k);
    }

    Key
    to_key(const std::string& name)
    {
        return all_keys().from_string_to_key(name);
    }

    std::string
    to_string(MouseButton button)
    {
        return all_mouse_buttons().from_key_to_string(button);
    }

    MouseButton
    to_mouse_button(const std::string& button)
    {
        return all_mouse_buttons().from_string_to_key(button);
    }

}
