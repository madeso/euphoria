#pragma once

#include "eu/core/key.h"


namespace eu::editor
{
    struct Editor;
    struct KeyboardState;

    struct Tool
    {
        Tool() = default;
        virtual ~Tool() = default;

        Tool(const Tool& other) = delete;
        void operator=(const Tool&) = delete;
        Tool(Tool&& other) = delete;
        void operator=(Tool&&) = delete;

        virtual bool
        is_busy(Editor* editor) = 0;


        virtual void
        update(Editor* editor) = 0;


        virtual void
        on_mouse(Editor* editor, core::MouseButton key, const KeyboardState& state, bool down) = 0;
        
        
        virtual void
        on_key(Editor* editor, core::Key key, bool down) = 0;
        
        
        virtual void
        on_scroll(Editor* editor, const v2& scroll) = 0;
        
        
        virtual void
        on_editor(Editor* editor) = 0;
    };
}
