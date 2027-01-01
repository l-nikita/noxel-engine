#pragma once

#include <unordered_map>
#include <glm/glm.hpp>
#include <SDL3/SDL.h>

#include "iinput.hpp"

namespace input
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class Input : public IInput
    {
    public:
        SYSTEM_METADATA( INPUT, "Input" );

    public:
        SysInit Initialize() override;
        void Shutdown() override;

        bool IsKeyDown( SDL_Scancode key ) override;
        bool IsKeyPressed( SDL_Scancode key ) override;
        bool IsKeyReleased( SDL_Scancode key ) override;

        bool IsButtonDown( std::uint8_t button ) override;
        bool IsButtonPressed( std::uint8_t button ) override;
        bool IsButtonReleased( std::uint8_t button ) override;

        void Reset() override;

        void SetRelativeMouseMode( bool value ) override;
        bool GetRelativeMouseMode() override;

        glm::vec2 GetMousePos() override;
        glm::vec2 GetMouseDelta() override;
        glm::vec2 GetMouseScroll() override;

        void OnKey( SDL_KeyboardEvent keyEvent ) override;
        void OnMouseMotion( SDL_MouseMotionEvent mouseEvent ) override;
        void OnMouseButton( SDL_MouseButtonEvent buttonEvent ) override;
        void OnMouseWheel( SDL_MouseWheelEvent wheelEvent ) override;

    private:
        glm::vec2 m_scrollDelta;

        std::unordered_map<SDL_Scancode, bool> m_keyDown;
        std::unordered_map<SDL_Scancode, bool> m_keyPressed;
        std::unordered_map<SDL_Scancode, bool> m_keyReleased;

        std::unordered_map<std::uint8_t, bool> m_mouseDown;
        std::unordered_map<std::uint8_t, bool> m_mousePressed;
        std::unordered_map<std::uint8_t, bool> m_mouseReleased;
    };
}
